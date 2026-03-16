# Landscape And Weather Ingest

## Overview

Phase 2 adds a bounded ingest contract for preprocessed landscape and weather inputs.

The runtime does not parse GIS formats inside the timestep loop. Instead, the loader normalizes repo-supported inputs into engine-native `LandscapeStatic` and `WeatherTimeline` objects before simulation starts.

Primary API surface:

- `include/wf/ingest.hpp`
- `src/ingest.cpp`
- `include/wf/scenario_prep.hpp`
- `src/scenario_prep.cpp`

## Supported Inputs

### Landscape manifest

The entrypoint is a line-based manifest with `key=value` pairs.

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

The repo now also supports an offline source-manifest format for preparing runtime landscape packages from vegetation-class rasters.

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

### Vegetation mapping CSV

The mapping table must use the exact header:

```text
source_id,fuel_model_id
```

Rules:

- `source_id` values must be unique
- every non-nodata vegetation class present in the source raster must appear in the mapping csv
- `fuel_model_id` values are written directly into the emitted runtime package, so standard nonburnable IDs and the repo-local `0` alias behave exactly as they do elsewhere in the runtime

### Arc ASCII rasters

Supported landscape layers are aligned Arc ASCII rasters.

Assumptions:

- all required layers share the same `ncols`, `nrows`, `cellsize`, and origin
- input rows use the standard Arc ASCII top-row-first ordering
- the loader flips rows into the engine's lower-left-origin `Grid2D` layout
- `xllcenter`/`yllcenter` and `xllcorner`/`yllcorner` are both accepted, but center/corner declarations cannot be mixed within one raster

Nodata handling:

- `fuel_model_id` may use `NODATA_value`; those cells map to `fuel_model_id_nodata` and become nonburnable by default
- `burnable_mask` may use `NODATA_value`; those cells import as `0`
- nodata is not accepted in elevation, canopy, slope, or aspect rasters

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

## Normalization Rules

- `canopy_cover` is scaled, clamped nonnegative, then clamped to `[0, 1]`
- `canopy_base_height_m` and `canopy_bulk_density` are scaled and clamped nonnegative
- if no `burnable_mask` is supplied, burnability is derived from fuel IDs
- standard nonburnable fuel IDs `91`, `92`, `93`, `98`, `99`, plus the repo-local alias `0`, always force `burnable_mask=0`
- direct slope components are imported as unitless rise/run gradients after `slope_component_scale`
- slope/aspect imports treat aspect as downslope azimuth clockwise from north and convert it into upslope `slope_x` and `slope_y` components
- elevation-derived slope uses finite differences over the imported elevation grid
- weather path loading now accepts either scalar CSV or weather manifest input; `loadWeatherTimelineFromPath(...)` dispatches by file extension
- the offline vegetation-package builder preserves the existing scaling keys and slope-mode choices when it emits a runtime landscape manifest

## Sample Fixture And Smoke Path

Checked-in sample inputs live under:

- `data/fixtures/ingest_sample/`

Smoke validation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape\Debug\ingest_sample\landscape.manifest
```

The managed smoke script runs `wildfire_ingest_smoke.exe` against the checked-in sample manifest and weather CSV.

The managed landscape-prep script runs `wildfire_prepare_landscape.exe` against the checked-in vegetation-source fixture and emits a standard runtime package under `out\prepared_landscape\<Configuration>\ingest_sample`.

The same smoke path can also run the checked-in gridded weather fixture:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather data\fixtures\ingest_sample\weather_gridded.manifest
```

## Current Limits

- no raw GeoTIFF parsing in this repo
- no reprojection or alignment of mismatched raster sources
- no LANDFIRE download automation
- no embedded provider-specific vegetation heuristics beyond the explicit user-supplied mapping csv
- no runtime parsing inside the solver loop

These exclusions are intentional. They keep the ingest slice aligned with the project's realtime-first performance budget and zero-extra-dependency constraint.

