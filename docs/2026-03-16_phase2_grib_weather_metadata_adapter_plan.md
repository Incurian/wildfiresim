# Phase 2 GRIB Weather Metadata Adapter Plan

## Overview

This slice extends the existing raster-weather seam with a bounded GRIB2 metadata adapter that emits the already-validated `wf_raster_weather_source_v1` contract instead of changing runtime ingest.

The repo now has a generalized raster-weather preprocessor with explicit path, subdataset, and band selectors, but provider-side weather automation is still missing. The next bounded step is to autodiscover standard weather fields, times, and unit scales from local GRIB2 band metadata, then reuse the existing raster-weather preparation path.

## Scope

Included:

- add a GRIB weather source-manifest format for local GRIB2 files plus a target grid
- add a Python metadata-expander that scans GRIB band tags, discovers the required weather fields per valid time, and emits a generated `wf_raster_weather_source_v1` manifest plus frame table
- add a managed PowerShell wrapper that runs the GRIB adapter, then reuses `scripts/prepare_weather_raster.ps1` for final weather-package emission
- add a checked-in tiny GFS GRIB2 fixture with provenance notes and deterministic local smoke coverage
- make the Python weather-prep tools auto-detect rasterio's packaged `gdal_data` path when `GDAL_DATA` is unset so the GRIB driver resolves its lookup tables reliably

Deferred:

- live weather download automation from NOMADS or other provider APIs
- product-family autodiscovery beyond the bounded GFS-style tag rules in this slice
- precipitation accumulation heuristics for statistically processed GRIB products
- NetCDF or GRIB variable autodiscovery inside the generalized raster-weather tool itself

Excluded:

- runtime ingest changes
- direct runtime parsing of GRIB products
- live weather streaming or hot reload

## Design Decisions And Rationale

- Keep runtime ingest unchanged. The engine should still only load scalar CSV or `wf_weather_manifest_v1` plus aligned Arc ASCII keyframes.
- Follow the established provider-adapter pattern: the new GRIB tool should emit the existing raster-weather source contract, and the managed wrapper should reuse the existing raster-weather prep script.
- Bound the first GRIB slice to local files and metadata autodiscovery. That closes the most immediate weather automation gap without binding the repo to a live provider or network dependency yet.
- Use real GRIB metadata from a checked-in GFS subset fixture instead of synthetic guessed tags so the autodiscovery rules are anchored to an actual provider surface.
- Handle ambiguous matches explicitly. If a valid time has duplicate candidate bands for the same field, the manifest must provide enough filter keys to make the selection deterministic, or the tool should fail clearly.

## Implementation Details

- `tools/prepare_weather_grib.py`: local GRIB2 metadata-expander that emits a generated `wf_raster_weather_source_v1` manifest plus selector frame table
- `scripts/prepare_weather_grib.ps1`: managed wrapper for the GRIB metadata-adapter workflow
- `tools/prepare_weather_raster.py`: auto-detect rasterio's packaged `gdal_data` path when `GDAL_DATA` is unset so selector-driven GRIB reads stay reliable
- `data/fixtures/weather_grib_sample/`: checked-in GFS subset fixture, GRIB source manifest, and provenance notes
- `README.md`, `docs/landscape_weather_ingest.md`, `docs/toolchain_and_determinism.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, `AGENTS.md`: record the new GRIB workflow and update the remaining weather gap

GRIB source-manifest responsibilities:

- define the target output grid through an aligned raster path
- define local GRIB file discovery through an explicit glob
- define bounded per-field metadata filters such as `GRIB_ELEMENT`, `GRIB_SHORT_NAME`, and optional `GRIB_PDS_PDTN`
- preserve explicit scale factors so unit conversion still stays visible in the manifest rather than hidden inside the tool

Generated output responsibilities:

- emit a generated `wf_raster_weather_source_v1`
- emit a generated selector frame table with one row per discovered valid time
- preserve the original GRIB files as the selector inputs and point each field at the matching band index
- reject missing times, duplicate matches, unsupported units, or non-monotonic discovered valid times

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_grib.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_raster.ps1 -Configuration Debug -SourceManifest out\prepared_weather_grib\Debug\ingest_sample\generated\weather_raster_source.manifest -OutputDir out\prepared_weather_grib_rerun\Debug\ingest_sample`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_grib\Debug\ingest_sample\weather\weather.manifest`
- compare the emitted-weather ingest smoke digest across repeated GRIB-prep runs

## Current Status

- this slice is complete and validated locally

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Implement the GRIB metadata-expander and managed wrapper
- [x] Add the checked-in GRIB fixture and provenance notes
- [x] Validate the GRIB adapter plus downstream raster-weather workflow
- [x] Update the repo docs and current handoff
- [x] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `README.md` with the new GRIB weather workflow
- update `docs/landscape_weather_ingest.md` with the new GRIB manifest contract and generated raster-weather seam
- update `docs/toolchain_and_determinism.md` with the managed GRIB validation path and `GDAL_DATA` note
- update `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, and `AGENTS.md` so the remaining weather gap stays accurate

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`: `GIS_DEPS_READY rasterio=1.4.4`
- the managed GRIB workflow autodetected rasterio's packaged `gdal_data` path from `C:\Users\inc\anaconda3\Lib\site-packages\rasterio\gdal_data`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_grib.ps1 -Configuration Debug`: `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `GRIB_WEATHER_PACKAGE_READY ...`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_raster.ps1 -Configuration Debug -SourceManifest out\prepared_weather_grib\Debug\ingest_sample\generated\weather_raster_source.manifest -OutputDir out\prepared_weather_grib_rerun\Debug\ingest_sample`: `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_grib\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_grib_rerun\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
