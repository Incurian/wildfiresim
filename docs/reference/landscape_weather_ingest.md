# Landscape And Weather Ingest

## Overview

Phase 2 adds a bounded ingest contract for landscape and weather inputs, plus optional offline preparation paths for turning source rasters into the runtime package format.

The runtime does not parse GIS formats inside the timestep loop. Instead, the loader normalizes repo-supported inputs into engine-native `LandscapeStatic` and `WeatherTimeline` objects before simulation starts.

Primary surfaces:

- `include/wf/ingest.hpp`
- `src/ingest.cpp`
- `include/wf/scenario_prep.hpp`
- `src/scenario_prep.cpp`
- `tools/prepare_landscape_landfire.py`
- `tools/prepare_landscape_landfire_bundle.py`
- `tools/prepare_landscape_landfire_lfps.py`
- `tools/prepare_landscape_custom_bundle.py`
- `tools/prepare_landscape_geotiff.py`
- `tools/prepare_weather_geotiff.py`
- `tools/prepare_weather_raster.py`
- `tools/prepare_weather_grib.py`
- `tools/prepare_weather_gfs_nomads.py`
- `tools/prepare_weather_hrrr_nomads.py`
- `scripts/prepare_landscape.ps1`
- `scripts/install_gis_deps.ps1`
- `scripts/prepare_landscape_landfire.ps1`
- `scripts/prepare_landscape_landfire_bundle.ps1`
- `scripts/prepare_landscape_landfire_lfps.ps1`
- `scripts/prepare_landscape_canonical.ps1`
- `scripts/prepare_landscape_custom.ps1`
- `scripts/prepare_landscape_geotiff.ps1`
- `scripts/prepare_weather_canonical.ps1`
- `scripts/prepare_weather_custom.ps1`
- `scripts/prepare_weather_geotiff.ps1`
- `scripts/prepare_weather_raster.ps1`
- `scripts/prepare_weather_grib.ps1`
- `scripts/prepare_weather_gfs_nomads.ps1`
- `scripts/prepare_weather_hrrr_nomads.ps1`

User-facing workflow split:

- use `scripts/prepare_landscape_canonical.ps1` for canonical landscape sources such as LANDFIRE-style bundles, explicit LANDFIRE rasters, and LFPS
- use `scripts/prepare_landscape_custom.ps1` for user-supplied local landscape bundles, generic GeoTIFF source manifests, or already aligned Arc ASCII source manifests
- use `scripts/prepare_weather_canonical.ps1` for canonical provider-backed weather sources such as GFS/NOMADS and HRRR/NOMADS
- use `scripts/prepare_weather_custom.ps1` for user-supplied local weather data through CSV, gridded weather manifests, GeoTIFF weather sources, generalized raster-weather sources, or local GRIB sources
- terrain is part of the landscape package workflow in both the canonical and custom paths; it is not a separate runtime ingest product

## Supported Inputs

### Landscape manifest

The runtime entrypoint is a line-based manifest with `key=value` pairs.

Required keys:

- `format=wf_landscape_manifest_v1`
- `fuel_model_id`
- `elevation_m`
- `canopy_cover`
- `canopy_base_height_m`
- `canopy_bulk_density`

Optional keys:

- `burnable_mask`
- `fuel_model_id_nodata`
- `elevation_scale`
- `canopy_cover_scale`
- `canopy_base_height_scale`
- `canopy_bulk_density_scale`
- `slope_component_scale`

Exactly one slope mode must be selected:

- direct components: `slope_x` and `slope_y`
- slope/aspect rasters: `slope_degrees` and `aspect_degrees`
- derived slope: `derive_slope_from_elevation=true`

Relative paths resolve from the manifest directory.

### Vegetation source manifest

The repo also supports an offline source-manifest format for preparing runtime landscape packages from aligned vegetation-class rasters.

Required keys:

- `format=wf_vegetation_source_manifest_v1`
- `vegetation_id`
- `fuel_mapping_csv`
- `elevation_m`
- `canopy_cover`
- `canopy_base_height_m`
- `canopy_bulk_density`

Optional keys:

- `burnable_mask`
- `fuel_model_id_nodata`
- `canopy_cover_scale`
- `canopy_base_height_scale`
- `canopy_bulk_density_scale`
- `slope_component_scale`

Exactly one slope mode must be selected:

- direct components: `slope_x` and `slope_y`
- slope/aspect rasters: `slope_degrees` and `aspect_degrees`
- derived slope: `derive_slope_from_elevation=true`

The builder reads this source manifest, validates that all referenced rasters share the same geometry, maps vegetation classes through the provided CSV, and emits a standard `wf_landscape_manifest_v1` package.

### GeoTIFF landscape source manifest

The raw-raster preparation entrypoint is also a line-based manifest.

Required keys:

- `format=wf_geotiff_landscape_source_v1`
- `target_grid`
- `vegetation_id`
- `fuel_mapping_csv`
- `elevation_m`
- `canopy_cover`
- `canopy_base_height_m`
- `canopy_bulk_density`

Optional keys:

- `burnable_mask`
- `fuel_model_id_nodata`
- `canopy_cover_scale`
- `canopy_base_height_scale`
- `canopy_bulk_density_scale`
- `slope_component_scale`

Exactly one slope mode must be selected:

- direct components: `slope_x` and `slope_y`
- slope/aspect rasters: `slope_degrees` and `aspect_degrees`
- derived slope: `derive_slope_from_elevation=true`

Rules:

- relative paths resolve from the GeoTIFF manifest directory
- `target_grid` defines the output width, height, affine transform, and CRS for the aligned Arc ASCII intermediates
- the target grid must use a projected CRS, be north-up, and use square pixels
- categorical rasters (`vegetation_id`, `burnable_mask`) are resampled with nearest-neighbor
- continuous rasters (`elevation_m`, canopy fields, slope fields) are resampled with bilinear interpolation
- the tool emits aligned `.asc` layers plus a generated `vegetation_source.manifest`, then the existing landscape builder emits the final runtime package

### LANDFIRE landscape source manifest

The provider-specific LANDFIRE preparation entrypoint is also a line-based manifest.

Required keys:

- `format=wf_landfire_landscape_source_v1`
- `fuel_model_id`
- `elevation_m`
- `canopy_cover_pct`
- `canopy_base_height_dm`
- `canopy_bulk_density_gpm3`

Optional keys:

- `target_grid`
- `burnable_mask`
- `fuel_model_id_nodata`

Exactly one slope mode must be selected:

- direct components: `slope_x_permille` and `slope_y_permille`
- slope/aspect rasters: `slope_degrees` and `aspect_degrees`
- derived slope: `derive_slope_from_elevation=true`

Rules:

- relative paths resolve from the LANDFIRE manifest directory
- if `target_grid` is omitted, the `fuel_model_id` raster defines the output grid
- `fuel_model_id` is treated as a direct FBFM40-style fuel raster rather than a vegetation-class raster
- every non-nodata fuel value must already exist in the checked-in Scott/Burgan catalog or be the repo-local `0` alias
- direct slope components are interpreted as permille and automatically scaled by `0.001`
- canopy cover, canopy base height, and canopy bulk density fields automatically apply the existing `0.01`, `0.1`, and `0.001` scale factors
- the LANDFIRE adapter emits a generated identity mapping CSV plus a generated generic GeoTIFF source manifest, then the existing GeoTIFF preprocessor and landscape builder emit the final runtime package

### LANDFIRE bundle autodiscovery

The repo also supports a local bundle-driven preparation entrypoint through `tools/prepare_landscape_landfire_bundle.py` and `scripts/prepare_landscape_landfire_bundle.ps1`.

Input shape:

- a local directory or `.zip` archive
- raster filenames that include bounded LANDFIRE-style tokens for required layers

Required autodiscovery roles:

- `fuel_model_id` via filenames containing `fbfm40`
- `elevation_m` via filenames containing `elev`, `elevation`, or `dem`
- `canopy_cover_pct` via filenames containing `cc` or `canopy_cover`
- `canopy_base_height_dm` via filenames containing `cbh` or `canopy_base_height`
- `canopy_bulk_density_gpm3` via filenames containing `cbd` or `canopy_bulk_density`

Optional autodiscovery roles:

- `burnable_mask`
- direct slope components via `slpx` and `slpy`
- slope/aspect via `slope` and `aspect`

Rules:

- the bundle tool recursively scans raster files inside the directory or extracted zip archive
- exactly one file must match each required role
- if both direct slope components are found, they are preferred
- otherwise, if both slope and aspect are found, they are used
- otherwise slope is derived from elevation
- the bundle tool emits a generated `wf_landfire_landscape_source_v1` manifest, then the existing LANDFIRE adapter, GeoTIFF preprocessor, and landscape builder emit the final runtime package

### LANDFIRE LFPS source manifest

The repo also supports an LFPS-driven preparation entrypoint through `tools/prepare_landscape_landfire_lfps.py` and `scripts/prepare_landscape_landfire_lfps.ps1`.

Required keys:

- `format=wf_landfire_lfps_source_v1`
- `email`
- `area_of_interest`
- `area_of_interest_coordinate_system`
- `elevation_layer`
- `slope_degrees_layer`
- `aspect_degrees_layer`
- `fuel_model_id_layer`
- `canopy_cover_pct_layer`
- `canopy_base_height_dm_layer`
- `canopy_bulk_density_gpm3_layer`

Optional keys:

- `api_base_url`
- `output_projection`
- `output_resolution`
- `resample_method`
- `resolve_layers`
- `products_catalog_json`
- `elevation_layer_version`
- `slope_degrees_layer_version`
- `aspect_degrees_layer_version`
- `fuel_model_id_layer_version`
- `canopy_cover_pct_layer_version`
- `canopy_base_height_dm_layer_version`
- `canopy_bulk_density_gpm3_layer_version`
- `burnable_mask_layer`
- `burnable_mask_layer_version`
- `fuel_model_id_nodata`

Rules:

- the manifest records LFPS job inputs rather than local raster paths
- the required layer-role keys define the exact `Layer_List` order used for live LFPS submission and fallback band mapping after any optional catalog resolution
- when `resolve_layers=true`, each layer key may contain either a catalog acronym such as `FBFM40` or an exact LFPS layer code; the tool resolves those values through the live LFPS `/api/products` catalog or a local `products_catalog_json` fixture before submission
- optional per-layer `*_layer_version` keys pin catalog resolution to a specific version; without them, acronym-based resolution chooses the latest unique version for that acronym
- when `scripts/prepare_landscape_landfire_lfps.ps1` runs without `-DownloadArchive`, the tool submits the LFPS job, polls the job status, downloads the returned zip archive, extracts the multiband GeoTIFF, and emits a generated `wf_landfire_landscape_source_v1` manifest
- when `-DownloadArchive` is provided, the tool replays a local LFPS-style zip archive for deterministic validation through the same downstream seam
- the managed wrapper exposes `-ResumeJobId`, `-ReuseExistingArchive`, and `-SkipHealthCheck` for live-job recovery and local archive reuse
- LFPS slope/aspect products are converted back into direct `slope_x_permille` and `slope_y_permille` rasters before the generated LANDFIRE manifest is emitted so the downstream package shape stays aligned with the existing validated landscape path
- the LFPS tool emits `lfps_run.json` with resolved layers, job progress, download metadata, archive digest, and emitted outputs, then emits a generated `wf_landfire_landscape_source_v1` manifest before the existing LANDFIRE adapter, GeoTIFF preprocessor, and landscape builder emit the final runtime package

### Vegetation mapping CSV

The mapping table must use the exact header:

```text
source_id,fuel_model_id
```

Rules:

- `source_id` values must be unique
- every non-nodata vegetation class present in the source raster must appear in the mapping CSV
- `fuel_model_id` values are written directly into the emitted runtime package, so standard nonburnable IDs and the repo-local `0` alias behave exactly as they do elsewhere in the runtime

### Arc ASCII rasters

Supported runtime and intermediate landscape layers are aligned Arc ASCII rasters.

Assumptions:

- all required layers share the same `ncols`, `nrows`, `cellsize`, and origin
- input rows use the standard Arc ASCII top-row-first ordering
- the loader flips rows into the engine's lower-left-origin `Grid2D` layout
- `xllcenter`/`yllcenter` and `xllcorner`/`yllcorner` are both accepted, but center/corner declarations cannot be mixed within one raster

Nodata handling:

- `fuel_model_id` may use `NODATA_value`; those cells map to `fuel_model_id_nodata` and become nonburnable by default
- `burnable_mask` may use `NODATA_value`; those cells import as `0`
- nodata is not accepted in elevation, canopy, slope, or aspect rasters

### GeoTIFF rasters

The optional offline GIS stage accepts single-band rasters that `rasterio` can open naturally, with GeoTIFF being the checked-in validation format.

Assumptions:

- each source raster carries a CRS and affine transform that `rasterio` can interpret
- source rasters may differ in CRS, cell size, extent, and alignment; the offline tool resolves that into the target grid before the C++ runtime sees the data
- nodata values are propagated into the Arc ASCII intermediates for categorical layers and are not accepted in required continuous outputs once they reach the runtime builder

### Weather CSV

Supported weather input is a scalar timeline CSV with the exact header:

```text
time_s,wind_u_mps,wind_v_mps,temp_c,rh_pct,precip_mmph
```

Rules:

- `time_s` values must be unique
- `rh_pct` must stay within `[0, 100]`
- `precip_mmph` must be nonnegative
- the imported values are replicated across the landscape domain into uniform weather fields

### Weather manifest

Gridded weather input is supported through a line-based manifest plus a frame table.

Manifest requirements:

- `format=wf_weather_manifest_v1`
- `frames_csv=<relative-or-absolute-path>`

Optional manifest keys:

- `wind_component_scale`
- `temp_c_scale`
- `rh_pct_scale`
- `precip_mmph_scale`

The frame table must use the exact header:

```text
time_s,wind_u_mps_path,wind_v_mps_path,temp_c_path,rh_pct_path,precip_mmph_path
```

Rules:

- each referenced path must point to an Arc ASCII raster aligned to the landscape grid
- frame-table paths resolve relative to the frame-table directory
- `time_s` values must be unique
- nodata is not accepted in gridded weather rasters
- `rh_pct` raster values must stay within `[0, 100]`
- `precip_mmph` raster values must be nonnegative
- wind and temperature rasters are accepted as signed scalar fields

### GeoTIFF weather source manifest

The optional raw-weather preparation entrypoint is also a line-based manifest.

Required keys:

- `format=wf_geotiff_weather_source_v1`
- `target_grid`
- `frames_csv`

Optional keys:

- `wind_component_scale`
- `temp_c_scale`
- `rh_pct_scale`
- `precip_mmph_scale`

Rules:

- relative paths resolve from the weather source manifest directory
- `target_grid` defines the output width, height, affine transform, and CRS for the aligned Arc ASCII weather intermediates
- the target grid must use a projected CRS, be north-up, and use square pixels
- the source `frames_csv` uses the same header as the runtime weather frame table, but the paths may point at raw rasterio-readable rasters instead of Arc ASCII
- source frame-table paths resolve relative to the source frame-table directory
- all weather rasters are treated as continuous fields and are resampled with bilinear interpolation
- aligned outputs may not contain nodata once emitted
- `rh_pct` and `precip_mmph` bounds are validated after applying the manifest scale factors
- the tool emits aligned `.asc` weather rasters plus a generated `wf_weather_manifest_v1` and generated runtime-style frame table

### Raster weather source manifest

The broader raster-weather preparation entrypoint is also a line-based manifest.

Required keys:

- `format=wf_raster_weather_source_v1`
- `target_grid_path`
- `frames_csv`

Optional keys:

- `target_grid_subdataset`
- `target_grid_band`
- `wind_component_scale`
- `temp_c_scale`
- `rh_pct_scale`
- `precip_mmph_scale`

The raster-weather frame table must use the exact header:

```text
time_s,wind_u_mps_path,wind_u_mps_subdataset,wind_u_mps_band,wind_v_mps_path,wind_v_mps_subdataset,wind_v_mps_band,temp_c_path,temp_c_subdataset,temp_c_band,rh_pct_path,rh_pct_subdataset,rh_pct_band,precip_mmph_path,precip_mmph_subdataset,precip_mmph_band
```

Rules:

- relative paths resolve from the source frame-table directory
- each field selector names a local raster path plus an optional subdataset string and a required 1-based band index
- `target_grid_path` plus the optional target-grid selector define the output width, height, affine transform, and CRS for the aligned Arc ASCII intermediates
- NetCDF subdataset selectors are encoded as the raw variable name and are expanded into GDAL `NETCDF:"...":<subdataset>` open strings by the tool
- the first generalized raster-weather slice keeps selector mapping explicit; it does not autodiscover variables or times from product metadata
- all selected weather rasters are treated as continuous fields and are resampled with bilinear interpolation
- aligned outputs may not contain nodata once emitted
- `rh_pct` and `precip_mmph` bounds are validated after applying the manifest scale factors
- the tool emits aligned `.asc` weather rasters plus a generated `wf_weather_manifest_v1` and generated runtime-style frame table

### GRIB weather source manifest

The bounded GRIB weather preparation entrypoint is also a line-based manifest.

Required keys:

- `format=wf_grib_weather_source_v1`
- `target_grid`
- `grib_glob`

Optional keys:

- `wind_component_scale`
- `temp_c_scale`
- `rh_pct_scale`
- `precip_mmph_scale`
- `<field>_element`
- `<field>_short_name`
- `<field>_comment_contains`
- `<field>_expected_unit`
- `<field>_pds_pdtn`

Supported field names for the optional metadata-filter keys:

- `wind_u_mps`
- `wind_v_mps`
- `temp_c`
- `rh_pct`
- `precip_mmph`

Rules:

- relative paths resolve from the GRIB source manifest directory
- `target_grid` points at any rasterio-readable target raster that already carries the projected output CRS and affine transform
- `grib_glob` is resolved relative to the manifest directory and must match one or more local `.grb`, `.grb2`, `.grib`, or `.grib2` files
- the adapter scans GRIB band metadata and groups matches by `GRIB_VALID_TIME`, falling back to `GRIB_REF_TIME + GRIB_FORECAST_SECONDS` when needed
- field matching is bounded to `GRIB_ELEMENT`, `GRIB_SHORT_NAME`, optional `GRIB_COMMENT` substring matching, and optional `GRIB_PDS_PDTN`
- the checked-in defaults match the GFS subset fixture: `UGRD` and `VGRD` at `10-HTGL`, `TMP` and `RH` at `2-HTGL`, and `PRATE` at `0-SFC` with `GRIB_PDS_PDTN=0`
- each valid time must resolve exactly one matching band per required weather field after the configured filters are applied
- the adapter emits a generated `wf_raster_weather_source_v1` manifest plus selector frame table, then the existing raster-weather preprocessor emits the final `wf_weather_manifest_v1`

### GFS NOMADS weather source manifest

The bounded GFS/NOMADS weather preparation entrypoint is also a line-based manifest.

Required keys:

- `format=wf_gfs_nomads_weather_source_v1`
- `target_grid`
- `forecast_hours`
- `leftlon`
- `rightlon`
- `toplat`
- `bottomlat`

Optional keys:

- `cycle_selector`
- `cycle_date_utc`
- `cycle_hour_utc`
- `cycle_listing_root`
- `api_base_url`
- `wind_component_scale`
- `temp_c_scale`
- `rh_pct_scale`
- `precip_mmph_scale`

Rules:

- relative paths resolve from the NOMADS source manifest directory
- `cycle_selector` defaults to `explicit`
- `cycle_date_utc` uses `YYYYMMDD`, and `cycle_hour_utc` is currently bounded to the standard GFS cycle hours `0`, `6`, `12`, or `18`
- `cycle_selector=explicit` requires both `cycle_date_utc` and `cycle_hour_utc`
- `cycle_selector=latest_available` forbids `cycle_date_utc` and `cycle_hour_utc`, then resolves the newest publish-ready GFS cycle that contains all requested forecast hours
- `cycle_listing_root` is optional and is only used for `cycle_selector=latest_available`; if omitted, the adapter uses the official NOMADS GFS product listing root, while the managed wrapper defaults to the checked-in local listing mirror for deterministic fixture-backed validation when `-ResolveLatestCycle` is used without `-UseLiveDownload`
- `forecast_hours` is a comma-separated list of nonnegative forecast hours; the adapter downloads one GRIB file per requested hour
- the bounded NOMADS slice is fixed to the official GFS 0.25 degree filter endpoint and the required weather fields used elsewhere in the repo: `UGRD`, `VGRD`, `TMP`, `RH`, and `PRATE` across the existing 10 m, 2 m, and surface levels
- the managed wrapper defaults to the checked-in GRIB fixture directory for deterministic validation, `-ResolveLatestCycle` switches the default source manifest to the latest-cycle selector contract, and `-UseLiveDownload` switches the same source manifest to the live NOMADS filter plus live listing path
- the adapter emits a generated `wf_grib_weather_source_v1` manifest plus `weather_nomads_run.json`, records the resolved cycle selector/date/hour in that metadata, then the existing GRIB adapter and raster-weather preprocessor emit the final runtime weather package

### HRRR NOMADS weather source manifest

The bounded HRRR/NOMADS weather preparation entrypoint is also a line-based manifest.

Required keys:

- `format=wf_hrrr_nomads_weather_source_v1`
- `target_grid`
- `forecast_hours`
- `leftlon`
- `rightlon`
- `toplat`
- `bottomlat`

Optional keys:

- `cycle_selector`
- `cycle_date_utc`
- `cycle_hour_utc`
- `cycle_listing_root`
- `api_base_url`
- `wind_component_scale`
- `temp_c_scale`
- `rh_pct_scale`
- `precip_mmph_scale`

Rules:

- relative paths resolve from the HRRR source manifest directory
- `cycle_selector` defaults to `explicit`
- `cycle_date_utc` uses `YYYYMMDD`, and `cycle_hour_utc` is currently bounded to the hourly HRRR cycle range `0` through `23`
- `cycle_selector=explicit` requires both `cycle_date_utc` and `cycle_hour_utc`
- `cycle_selector=latest_available` forbids `cycle_date_utc` and `cycle_hour_utc`, then resolves the newest publish-ready HRRR cycle that contains all requested forecast hours
- `cycle_listing_root` is optional and is only used for `cycle_selector=latest_available`; if omitted, the adapter uses the official NOMADS HRRR product listing root, while the managed wrapper defaults to the checked-in local listing mirror for deterministic fixture-backed validation when `-ResolveLatestCycle` is used without `-UseLiveDownload`
- `forecast_hours` is a comma-separated list of nonnegative forecast hours; the adapter downloads one GRIB file per requested hour
- the bounded HRRR slice is fixed to the official HRRR 2D CONUS filter endpoint and the same required weather fields used elsewhere in the repo: `UGRD`, `VGRD`, `TMP`, `RH`, and `PRATE` across the existing 10 m, 2 m, and surface levels
- the managed wrapper defaults to the checked-in HRRR subset fixture directory for deterministic validation, `-ResolveLatestCycle` switches the default source manifest to the latest-cycle selector contract, and `-UseLiveDownload` switches the same source manifest to the live HRRR filter plus live listing path
- the adapter emits a generated `wf_grib_weather_source_v1` manifest plus `weather_hrrr_run.json`, records the resolved cycle selector/date/hour in that metadata, then the existing GRIB adapter and raster-weather preprocessor emit the final runtime weather package

## Normalization Rules

- `canopy_cover` is scaled, clamped nonnegative, then clamped to `[0, 1]`
- `canopy_base_height_m` and `canopy_bulk_density` are scaled and clamped nonnegative
- if no `burnable_mask` is supplied, burnability is derived from fuel IDs
- standard nonburnable fuel IDs `91`, `92`, `93`, `98`, `99`, plus the repo-local alias `0`, always force `burnable_mask=0`
- direct slope components are imported as unitless rise/run gradients after `slope_component_scale`
- slope/aspect imports treat aspect as downslope azimuth clockwise from north and convert it into upslope `slope_x` and `slope_y` components
- elevation-derived slope uses finite differences over the imported elevation grid
- weather path loading accepts either scalar CSV or weather manifest input; `loadWeatherTimelineFromPath(...)` dispatches by file extension
- the offline vegetation-package builder preserves the same scaling keys and slope-mode choices when it emits a runtime landscape manifest
- the offline GeoTIFF preprocessor preserves the same scaling keys and slope-mode choices when it emits aligned Arc ASCII intermediates for the landscape-package builder
- the offline raw-weather GeoTIFF preprocessor preserves the same weather scaling keys when it emits aligned Arc ASCII keyframes plus a runtime weather manifest
- the offline GRIB weather adapter preserves that same seam by autodiscovering local GRIB bands into a generated `wf_raster_weather_source_v1` manifest before reuse of the raster-weather preprocessor
- the offline GFS/NOMADS weather adapter preserves that same seam by downloading or reusing local GRIB subset files into a generated `wf_grib_weather_source_v1` manifest before reuse of the GRIB adapter, and it can resolve the latest publish-ready GFS cycle from either the official NOMADS directory listings or the checked-in local listing mirror
- the offline HRRR/NOMADS weather adapter preserves that same seam by downloading or reusing local GRIB subset files into a generated `wf_grib_weather_source_v1` manifest before reuse of the GRIB adapter, and it can resolve the latest publish-ready HRRR cycle from either the official NOMADS directory listings or the checked-in local listing mirror
- the offline LANDFIRE adapter preserves the same runtime seam by auto-generating a generic GeoTIFF source manifest plus an identity mapping CSV for direct fuel-model rasters
- the offline LANDFIRE bundle autodiscovery step preserves that same seam by auto-generating a `wf_landfire_landscape_source_v1` manifest from a local directory or zip archive before reuse of the LANDFIRE adapter
- the offline LFPS downloader preserves that same seam by downloading or replaying an LFPS archive, splitting the multiband GeoTIFF, converting slope/aspect back into direct slope components, and auto-generating a `wf_landfire_landscape_source_v1` manifest before reuse of the LANDFIRE adapter

## Sample Fixtures And Smoke Paths

Checked-in sample inputs live under:

- `data/fixtures/ingest_sample/`
- `data/fixtures/geotiff_sample/`
- `data/fixtures/weather_geotiff_sample/`
- `data/fixtures/weather_raster_sample/`
- `data/fixtures/weather_grib_sample/`
- `data/fixtures/weather_gfs_nomads_sample/`
- `data/fixtures/weather_hrrr_nomads_sample/`
- `data/fixtures/landfire_sample/`
- `data/fixtures/landfire_bundle_sample/`
- `data/fixtures/landfire_lfps_sample/`

Aligned-raster smoke validation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape\Debug\ingest_sample\landscape.manifest
```

Raw-GeoTIFF smoke validation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_geotiff.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_geotiff\Debug\ingest_sample\landscape\landscape.manifest
```

LANDFIRE adapter smoke validation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire\Debug\ingest_sample\landscape\landscape.manifest
```

LANDFIRE bundle smoke validation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_bundle.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_bundle\Debug\ingest_sample\landscape\landscape.manifest
```

LANDFIRE LFPS smoke validation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps\Debug\ingest_sample\landscape\landscape.manifest
```

LANDFIRE LFPS alias-resolution smoke validation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug -SourceManifest data\fixtures\landfire_lfps_sample\landfire_lfps_source_resolved.manifest -DownloadArchive data\fixtures\landfire_lfps_sample\landfire_lfps_download.zip -OutputDir out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug -SourceManifest data\fixtures\landfire_lfps_sample\landfire_lfps_source_resolved.manifest -DownloadArchive data\fixtures\landfire_lfps_sample\landfire_lfps_download.zip -OutputDir out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample -ReuseExistingArchive
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample\landscape\landscape.manifest
```

Raw-weather GeoTIFF smoke validation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_geotiff.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_geotiff\Debug\ingest_sample\weather\weather.manifest
```

Raster-weather smoke validation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_raster.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_raster\Debug\ingest_sample\weather\weather.manifest
```

GRIB weather smoke validation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_grib.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_grib\Debug\ingest_sample\weather\weather.manifest
```

GFS/NOMADS weather smoke validation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle -UseLiveDownload -OutputDir out\prepared_weather_gfs_nomads_latest_live\Debug\ingest_sample
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads\Debug\ingest_sample\weather\weather.manifest
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads_latest_live\Debug\ingest_sample\weather\weather.manifest
```

HRRR/NOMADS weather smoke validation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle -UseLiveDownload -OutputDir out\prepared_weather_hrrr_nomads_latest_live\Debug\ingest_sample
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_hrrr_nomads\Debug\ingest_sample\weather\weather.manifest
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_hrrr_nomads_latest_live\Debug\ingest_sample\weather\weather.manifest
```

The managed ingest smoke script runs `wildfire_ingest_smoke.exe` against either the checked-in aligned manifest or an emitted package. The managed aligned-raster prep script runs `wildfire_prepare_landscape.exe` against the checked-in vegetation-source fixture and emits a standard runtime package under `out\prepared_landscape\<Configuration>\ingest_sample`.

The managed GeoTIFF prep script first runs `tools\prepare_landscape_geotiff.py` to emit aligned Arc ASCII intermediates under `out\prepared_landscape_geotiff\<Configuration>\ingest_sample\aligned`, then reuses `wildfire_prepare_landscape.exe` to emit the final runtime package under `...\landscape`.

The managed raw-weather GeoTIFF prep script runs `tools\prepare_weather_geotiff.py`, which now forwards into the generalized raster-weather implementation while preserving the original GeoTIFF manifest contract, and emits a generated `wf_weather_manifest_v1`, generated frame table, and aligned Arc ASCII weather rasters under `out\prepared_weather_geotiff\<Configuration>\ingest_sample\weather`.

The managed raster-weather prep script runs `tools\prepare_weather_raster.py` to emit a generated `wf_weather_manifest_v1`, generated frame table, and aligned Arc ASCII weather rasters under `out\prepared_weather_raster\<Configuration>\ingest_sample\weather`.

The managed GRIB weather prep script first runs `tools\prepare_weather_grib.py` to scan local GRIB metadata and emit a generated `wf_raster_weather_source_v1` manifest plus selector frame table under `out\prepared_weather_grib\<Configuration>\ingest_sample\generated`, then reuses `scripts\prepare_weather_raster.ps1` to emit the final runtime weather package under `...\weather`.

The managed GFS/NOMADS weather prep script first runs `tools\prepare_weather_gfs_nomads.py` to either reuse the checked-in GFS subset fixture, resolve the latest publish-ready cycle through the checked-in local listing mirror, or resolve the latest publish-ready cycle from the official NOMADS listings and download the same bounded filter requests live under `out\prepared_weather_gfs_nomads\<Configuration>\ingest_sample\nomads`, emits `weather_nomads_run.json` plus a generated `weather_grib_source.manifest`, then reuses `scripts\prepare_weather_grib.ps1` and the existing raster-weather tool to emit the final runtime weather package under `...\weather`.

The managed HRRR/NOMADS weather prep script first runs `tools\prepare_weather_hrrr_nomads.py` to either reuse the checked-in HRRR subset fixture, resolve the latest publish-ready cycle through the checked-in local listing mirror, or resolve the latest publish-ready cycle from the official NOMADS listings and download the same bounded CONUS filter requests live under `out\prepared_weather_hrrr_nomads\<Configuration>\ingest_sample\hrrr`, emits `weather_hrrr_run.json` plus a generated `weather_grib_source.manifest`, then reuses `scripts\prepare_weather_grib.ps1` and the existing raster-weather tool to emit the final runtime weather package under `...\weather`.

The managed LANDFIRE prep script first runs `tools\prepare_landscape_landfire.py` to emit a generated GeoTIFF source manifest plus identity mapping CSV under `out\prepared_landscape_landfire\<Configuration>\ingest_sample\generated`, then reuses `tools\prepare_landscape_geotiff.py` and `wildfire_prepare_landscape.exe` to emit the final runtime package under `...\landscape`.

The managed LANDFIRE bundle prep script first runs `tools\prepare_landscape_landfire_bundle.py` to extract and autodiscover a local bundle archive under `out\prepared_landscape_landfire_bundle\<Configuration>\ingest_sample\autodiscovered`, emits a generated `landfire_source.manifest`, then reuses the existing LANDFIRE, GeoTIFF, and landscape-package tools to emit the final runtime package under `...\landscape`.

The managed LFPS prep script first runs `tools\prepare_landscape_landfire_lfps.py` to either submit/poll/download a live LFPS job or replay a local LFPS-style archive under `out\prepared_landscape_landfire_lfps\<Configuration>\ingest_sample\lfps`, emits `lfps_run.json` plus a generated `landfire_source.manifest`, then reuses the existing LANDFIRE, GeoTIFF, and landscape-package tools to emit the final runtime package under `...\landscape`.

The managed landscape custom wrapper runs `tools\prepare_landscape_custom_bundle.py` when `-SourceType Bundle` is selected, emits a generated `wf_geotiff_landscape_source_v1` manifest plus either a copied or generated mapping CSV under `out\prepared_landscape_custom\<Configuration>\ingest_sample\generated`, then reuses `scripts\prepare_landscape_geotiff.ps1` to emit the final runtime package under `...\landscape`. The same wrapper can also dispatch directly to the existing aligned Arc ASCII and explicit GeoTIFF source-manifest paths.

The managed landscape canonical wrapper dispatches to the existing LANDFIRE bundle, explicit LANDFIRE, or LFPS workflows and emits the final runtime package under `out\prepared_landscape_canonical\<Configuration>\ingest_sample\landscape`.

The managed weather custom wrapper dispatches to the existing CSV, gridded manifest, GeoTIFF, raster-weather, or GRIB workflows and returns either the direct runtime weather path or the emitted package under `out\prepared_weather_custom\<Configuration>\ingest_sample\weather`.

The managed weather canonical wrapper dispatches to the existing GFS/NOMADS or HRRR/NOMADS workflows and emits the final runtime weather package under `out\prepared_weather_canonical\<Configuration>\ingest_sample\weather`.

The same smoke path can also run the checked-in gridded weather fixture:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather data\fixtures\ingest_sample\weather_gridded.manifest
```

## Current Limits

- live LFPS end-to-end smoke coverage still depends on a user-owned email address and the external LFPS job queue, even though the repo now has a hardened LFPS submit/status/download workflow, products-catalog resolution, persisted run metadata, archive reuse, and deterministic archive-backed validation
- local provider-style archive autodiscovery is now supported for bounded filename patterns, but broader provider/package variants are still not covered
- provider-specific direct-fuel support currently assumes FBFM40-style fuel rasters; non-FBFM40 source classifications still require an explicit mapping CSV through the vegetation-source or generic GeoTIFF path
- weather preprocessing now supports explicit GeoTIFF frame sets, broader raster-weather selectors through `wf_raster_weather_source_v1`, bounded local GRIB metadata autodiscovery through `wf_grib_weather_source_v1`, bounded GFS/NOMADS provider downloads plus latest-cycle discovery through `wf_gfs_nomads_weather_source_v1`, and bounded HRRR/NOMADS provider downloads plus latest-cycle discovery through `wf_hrrr_nomads_weather_source_v1`, but broader provider coverage beyond GFS and HRRR is still missing
- no runtime GIS parsing inside the solver loop
- the optional raw-GeoTIFF, raw-weather GeoTIFF, raster-weather, GRIB weather, GFS/NOMADS weather, explicit LANDFIRE, LANDFIRE bundle, and LFPS paths depend on Python plus `rasterio` from `requirements-gis.txt`

These exclusions are intentional. They keep runtime ingest lightweight while allowing heavier GIS reprojection and alignment to happen offline before the engine loads the final package.

