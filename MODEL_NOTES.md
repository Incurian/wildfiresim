# Model notes

This implementation is meant to be **more accurate without giving up real-time interaction on consumer hardware**.

## Included model features

### Surface spread
- Rothermel-style no-wind/no-slope spread
- vectoring of wind and slope contributions
- ellipse-based projection from head fire to arbitrary front normals
- blended open/sheltered wind adjustment via canopy cover
- bounded terrain-aware wind exposure and lee-shelter correction using the imported slope field
- verified Scott/Burgan standard fuel loads, characteristic SAV, bed depth, heat content, and dead moisture of extinction inputs

### Moisture
- 1h / 10h / 100h dead fuel moisture fields
- live herbaceous and live woody moisture fields
- wetting/drying equilibrium relaxation
- rain as a saturating wetting pulse
- dynamic herbaceous curing into the dead pool
- active-tile-aware cadence updates with per-cell catch-up and a full-grid fallback when no active region exists

### Crown linkage
- Van Wagner-style crown initiation threshold
- Cruz-style active/passive crown spread transition
- canopy cover, canopy base height, canopy bulk density, and foliar moisture inputs

### Interventions
- dozer lines as intensity-dependent barriers
- retardant as a longer-lived chemical suppression overlay
- water/hose treatment as a short-lived wetting overlay
- spotting ignitions are still allowed to cross line/barrier treatments when the landing cell can ignite

### Spotting
- stochastic, event-based spotting
- driven by edge intensity, wind speed, crown participation, and a fuel-specific spotting potential
- landing ignition probability reduced by high dead fuel moisture, water, retardant, and barriers
- spotting coefficients now live on explicit engine config surfaces so later case-study calibration can tune them without rewriting the runtime algorithm

### Reproducible ingest
- manifest-driven Arc ASCII landscape ingest for fuel, elevation, canopy, and burnable-mask layers
- scalar weather CSV ingest into the existing `WeatherTimeline` seam
- gridded Arc ASCII weather-keyframe ingest through a repo-owned weather manifest
- slope input via direct gradient components, slope/aspect rasters, or derivation from elevation
- checked-in sample fixtures and a dedicated ingest smoke path for importer validation
- offline vegetation-source packaging from aligned source rasters via an explicit vegetation-to-fuel mapping CSV
- optional rasterio-backed GeoTIFF reprojection and alignment into the same runtime landscape-package seam
- optional rasterio-backed weather preprocessing through the original raw-weather GeoTIFF manifest, a broader raster-weather selector manifest, a bounded local GRIB metadata adapter, and live-capable GFS/NOMADS plus HRRR/NOMADS downloaders for NetCDF/GRIB-style products into the same runtime weather-manifest seam
- a provider-specific LANDFIRE manifest adapter that accepts direct FBFM40-style fuel rasters and auto-generates the identity mapping needed by the existing package builder
- a local LANDFIRE bundle autodiscovery step that accepts a directory or zip archive, emits the existing LANDFIRE source manifest, and reuses the same downstream preparation path
- an LFPS LANDFIRE downloader/preparation step that can submit a live LANDFIRE Product Service job or replay a checked-in LFPS-style archive, resolve acronym-based layer requests through the LFPS products catalog, persist run metadata, and reuse a cached archive before emitting that same LANDFIRE source manifest seam

## Standard inputs now in place

The runtime fuel catalog is no longer an approximate family stand-in. Phase 1 replaced it with a checked-in Scott/Burgan transcription plus explicit provenance notes:

- canonical source table: [`data/fuel/scott_burgan_40_verified.csv`](data/fuel/scott_burgan_40_verified.csv)
- provenance notes: [`docs/fuel_catalog_provenance.md`](docs/fuel_catalog_provenance.md)

Source-backed runtime fuel fields now include:

- standard model IDs and names, including the standard nonburnable IDs
- dead/live loads
- dynamic versus static herbaceous behavior
- characteristic SAV
- fuel bed depth
- heat content
- dead moisture of extinction

Phase 2 also adds a repo-owned ingest contract for preprocessed landscapes and weather:

- contract notes: [`docs/landscape_weather_ingest.md`](docs/landscape_weather_ingest.md)
- sample fixture bundle: [`data/fixtures/ingest_sample/`](data/fixtures/ingest_sample)
- raw GeoTIFF sample fixture bundle: [`data/fixtures/geotiff_sample/`](data/fixtures/geotiff_sample)
- raw weather GeoTIFF sample fixture bundle: [`data/fixtures/weather_geotiff_sample/`](data/fixtures/weather_geotiff_sample)
- raster weather sample fixture bundle: [`data/fixtures/weather_raster_sample/`](data/fixtures/weather_raster_sample)
- GRIB weather sample fixture bundle: [`data/fixtures/weather_grib_sample/`](data/fixtures/weather_grib_sample)
- GFS/NOMADS weather sample fixture bundle: [`data/fixtures/weather_gfs_nomads_sample/`](data/fixtures/weather_gfs_nomads_sample)
- HRRR/NOMADS weather sample fixture bundle: [`data/fixtures/weather_hrrr_nomads_sample/`](data/fixtures/weather_hrrr_nomads_sample)
- LANDFIRE sample fixture bundle: [`data/fixtures/landfire_sample/`](data/fixtures/landfire_sample)
- LANDFIRE bundle sample fixture bundle: [`data/fixtures/landfire_bundle_sample/`](data/fixtures/landfire_bundle_sample)
- LANDFIRE LFPS sample fixture bundle: [`data/fixtures/landfire_lfps_sample/`](data/fixtures/landfire_lfps_sample)
- public importer API: [`include/wf/ingest.hpp`](include/wf/ingest.hpp)
- offline prep API: [`include/wf/scenario_prep.hpp`](include/wf/scenario_prep.hpp)

## Still simplified

The engine is still not a CFD or coupled atmosphere model. Important simplifications remain:

- `0` remains a repo-local nonburnable alias for legacy fixtures; it maps to `99 / NB9` behavior rather than representing a standard Scott/Burgan model ID
- several runtime fuel fields remain project heuristics because the current engine needs more than the standard catalog provides: live moisture of extinction, wind adjustment, retardant/water sensitivity, burn duration, spotting potential, and similar extension fields
- spotting distances and rates are calibrated heuristics, not a full Albini ember transport model
- moisture fields are spatially resolved but still use light-weight timelag relaxation instead of a full Nelson-class moisture model
- once a burning cell is well inside the burned region and no longer touches positive `phi`, the runtime now advances it with a cheaper burn-fraction / intensity-decay path instead of re-solving full spread every step
- large spread-work sets now use deterministic CFL sampling with conservative ROS inflation instead of exhaustive timestep scanning over every spread-work cell
- runtime landscape ingest still consumes aligned Arc ASCII rasters; generic raw GeoTIFF support, broader raster-weather support, the local GRIB metadata adapter, the GFS/NOMADS weather downloader, the LANDFIRE direct-fuel adapter, local LANDFIRE bundle autodiscovery, and LFPS remote download automation all exist only in the optional rasterio preprocessing tools, and live end-to-end LFPS validation still depends on a user-owned email address plus the external job queue even though the LFPS seam now has retries, health-check preflight, recovery metadata, archive reuse, and catalog-backed acronym resolution
- weather ingest now supports scalar timelines, pre-aligned gridded Arc ASCII keyframes, the raw-weather GeoTIFF compatibility path, broader raster-weather selectors, bounded GRIB metadata autodiscovery for local files, and bounded live GFS/NOMADS plus HRRR/NOMADS downloads with latest-cycle discovery, but it still does not cover broader provider families
- heat transfer, convection, and plume feedback are represented only indirectly through semi-empirical spread terms
- no ember size spectrum or explicit firebrand lofting physics
- no fuel consumption submodel beyond burn fraction / duration and intensity decay

## Best next upgrades that still fit the realtime budget

Priority has shifted away from additional fire-physics work until the remaining data, integration, and operational surfaces are in place.

1. extend ingest and offline preprocessing where it still fits the realtime budget, starting with broader provider coverage beyond the current raster-weather, GRIB, GFS/NOMADS, and HRRR/NOMADS seams
2. continue performance and operational hardening before adding more model complexity
3. add optional ensemble / Monte Carlo mode after the realtime path is trustworthy
4. defer further fire-physics changes until after the above, starting with perimeter/ignition handling, suppression tuning, or cleanup of remaining heuristic extension fields
5. leave spotting calibration and historical-perimeter validation at the end of that deferred model-improvement list

