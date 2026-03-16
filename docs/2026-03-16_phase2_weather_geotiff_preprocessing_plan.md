# Phase 2 Raw Weather GeoTIFF Preprocessing Plan

## Overview

This slice adds a bounded raw-weather preprocessing path on top of the existing gridded weather ingest seam.

The runtime already accepts a checked-in `wf_weather_manifest_v1` plus aligned Arc ASCII keyframes. The remaining near-term data gap is the offline step before that seam: turning raw raster weather fields into the exact runtime weather manifest format without pushing GIS parsing or reprojection into the solver loop.

## Scope

Included:

- add a GeoTIFF-backed weather source-manifest format for offline preprocessing
- add a repo-owned Python tool that reprojects and aligns raw weather rasters into Arc ASCII keyframes plus a generated runtime weather manifest
- add a managed PowerShell wrapper for the end-to-end raw-weather preparation path
- add a checked-in raw-weather sample fixture that reproduces the existing gridded-weather ingest smoke result after preprocessing
- update workflow, ingest-contract, and handoff docs for the new raw-weather seam

Deferred:

- NetCDF, GRIB, or direct operational weather-product parsing
- remote weather download or service integration
- temporal resampling beyond the existing keyframe timeline behavior
- sparse, compressed, or cloud-optimized storage formats

Excluded:

- runtime GIS parsing inside the simulation loop
- live weather streaming or hot reload
- coupled atmosphere or plume feedback

## Design Decisions And Rationale

- Keep runtime weather ingest unchanged. The solver should still only see a `wf_weather_manifest_v1` plus aligned Arc ASCII fields.
- Reuse the existing rasterio dependency and GeoTIFF-style target-grid contract instead of introducing a second GIS toolchain.
- Mirror the existing runtime frame-table schema for the raw source frame table so the generated output stays easy to inspect and compare.
- Treat all weather layers as continuous rasters and resample them with bilinear interpolation during preprocessing.
- Preserve explicit scale fields on the generated weather manifest so provider-specific unit conversions can stay in the manifest rather than being baked into the raster values.
- Add a checkpoint/commit item because this slice spans tooling, fixtures, docs, and validation.

## Implementation Details

- `tools/prepare_weather_geotiff.py`: parse the new raw-weather source manifest, reproject single-band rasters with rasterio, validate the aligned outputs, and emit a generated runtime weather manifest plus frame table
- `scripts/prepare_weather_geotiff.ps1`: managed wrapper that prepares the checked-in raw-weather sample or a supplied source manifest
- `data/fixtures/weather_geotiff_sample/`: checked-in raw-weather source manifest, frame table, and GeoTIFF rasters aligned back to the existing ingest sample after preprocessing
- `README.md`, `docs/landscape_weather_ingest.md`, `docs/toolchain_and_determinism.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, `AGENTS.md`: record the new workflow and update the remaining next gate

Raw-weather source-manifest responsibilities:

- define the output grid through a `target_grid` raster
- point to a raw frame table that names raster paths for `wind_u_mps`, `wind_v_mps`, `temp_c`, `rh_pct`, and `precip_mmph`
- optionally provide scale factors for wind, temperature, relative humidity, and precipitation

Generated output responsibilities:

- emit aligned Arc ASCII rasters for every weather field in every frame
- emit a generated `wf_weather_manifest_v1`
- emit a generated runtime-style frames CSV that points at the aligned Arc ASCII rasters
- reject outputs that still contain nodata or violate the runtime `rh_pct` and `precip_mmph` bounds after scaling

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_geotiff.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather data\fixtures\ingest_sample\weather_gridded.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_geotiff\Debug\ingest_sample\weather\weather.manifest`
- compare the emitted-weather ingest smoke digest against the checked-in gridded-weather fixture digest

## Current Status

- the raw-weather GeoTIFF preprocessing slice is complete locally
- validation is complete for the managed preparation script plus digest-matched ingest smoke against the checked-in gridded weather fixture

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Implement the raw-weather preprocessing tool
- [x] Add the managed preparation script and checked-in raw-weather sample fixture
- [x] Validate the end-to-end raw-weather-to-runtime-weather workflow
- [x] Update the repo docs and current handoff
- [ ] Create a post-validation checkpoint commit for the completed slice

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_geotiff.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather data\fixtures\ingest_sample\weather_gridded.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_geotiff\Debug\ingest_sample\weather\weather.manifest`
- emitted-weather ingest smoke digest matched the checked-in gridded-weather fixture: `81ab3321ce84a3af`

## Documentation Updates

- update `README.md` with the raw-weather preparation workflow
- update `docs/landscape_weather_ingest.md` with the raw-weather source-manifest contract and smoke path
- update `docs/toolchain_and_determinism.md` with the new managed validation path
- update `MODEL_NOTES.md` and `CODEX_HANDOVER.md` to reflect the new offline raw-weather seam and the remaining remote-download gap
- update `docs/wildfire_sim_development_plan.md` and `AGENTS.md` so the next data-pipeline gate is accurate
