# Phase 2 GFS NOMADS Weather Download Plan

## Overview

This slice extends the new GRIB weather seam with a live-capable provider adapter for NOAA NOMADS GFS 0.25 degree weather downloads without changing runtime ingest.

At slice start, the repo supported local GRIB metadata autodiscovery but still lacked provider-side weather download automation. This bounded follow-up closes that gap for the GFS/NOMADS 0.25 degree path by capturing a source manifest, downloading the required GRIB subsets for a requested cycle, emitting a generated `wf_grib_weather_source_v1` manifest, and then reusing the existing GRIB plus raster-weather preparation path.

## Scope

Included:

- add a GFS/NOMADS weather source-manifest format for exact cycle, forecast-hour, and subregion requests
- add a Python downloader that can either fetch GRIB subsets live from the official NOMADS filter endpoint or reuse a local fixture directory for deterministic validation
- emit a generated `wf_grib_weather_source_v1` manifest plus download metadata from that provider adapter
- add a managed PowerShell wrapper that runs the NOMADS adapter and then reuses `scripts/prepare_weather_grib.ps1` for final weather-package emission
- add a checked-in NOMADS source-manifest fixture that reuses the already-checked-in GFS GRIB subset for deterministic local validation

Deferred:

- additional NOMADS products beyond the bounded GFS 0.25 degree filter path
- automatic cycle discovery or “latest available” resolution
- multi-provider weather automation
- live cache eviction or larger download-management policy

Excluded:

- runtime ingest changes
- direct runtime parsing of provider downloads
- non-GFS provider download workflows

## Design Decisions And Rationale

- Preserve the existing seams. The new provider adapter should emit `wf_grib_weather_source_v1`, and then the existing GRIB adapter should emit `wf_raster_weather_source_v1`, and then the existing raster-weather tool should emit `wf_weather_manifest_v1`.
- Keep live download explicit. The managed wrapper should default to the checked-in fixture directory for deterministic validation and require an explicit live path for real network fetches.
- Bound the first provider-download slice to NOAA NOMADS GFS 0.25 degree filtering because the required query parameters are well-understood and the weather fields used by the engine are already present in that product family.
- Record download metadata in repo-local outputs so failures can be debugged without rerunning with extra logging.

## Implementation Details

- `tools/prepare_weather_gfs_nomads.py`: provider adapter that downloads or reuses GFS subset GRIB files and emits a generated `wf_grib_weather_source_v1` manifest plus metadata JSON
- `scripts/prepare_weather_gfs_nomads.ps1`: managed wrapper for the GFS/NOMADS workflow
- `data/fixtures/weather_gfs_nomads_sample/`: checked-in NOMADS source-manifest fixture for deterministic local validation
- `README.md`, `docs/landscape_weather_ingest.md`, `docs/toolchain_and_determinism.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, `AGENTS.md`: record the new workflow and update the remaining weather gap

GFS/NOMADS source-manifest responsibilities:

- define the target output grid through a raster path
- define the exact GFS cycle date and cycle hour in UTC
- define the forecast-hour list and requested bounding box
- preserve explicit weather scale factors so unit conversion remains visible in the manifest

Generated output responsibilities:

- download or reuse one GRIB file per requested forecast hour
- emit a generated `wf_grib_weather_source_v1`
- emit a metadata JSON file with the requested cycle, forecast hours, chosen mode, and resolved file paths
- keep the downstream GRIB adapter contract stable so only the provider layer changes here

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -UseLiveDownload`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads\Debug\ingest_sample\weather\weather.manifest`
- compare the emitted-weather ingest smoke digest between the fixture-backed and live-download paths when they target the same historical GFS cycle

## Current Status

- this slice is complete and validated locally

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Implement the GFS/NOMADS adapter and managed wrapper
- [x] Add the checked-in NOMADS source-manifest fixture
- [x] Validate the fixture-backed and live-download paths
- [x] Update the repo docs and current handoff
- [x] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `README.md` with the new GFS/NOMADS weather workflow
- update `docs/landscape_weather_ingest.md` with the new NOMADS manifest contract and generated GRIB seam
- update `docs/toolchain_and_determinism.md` with the managed NOMADS validation path
- update `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, and `AGENTS.md` so the remaining weather gap stays accurate

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`: `GIS_DEPS_READY rasterio=1.4.4`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug`: `GFS_NOMADS_READY ... download_mode=fixture files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `GFS_NOMADS_WEATHER_PACKAGE_READY ... download_mode=fixture`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -UseLiveDownload -OutputDir out\prepared_weather_gfs_nomads_live\Debug\ingest_sample`: `GFS_NOMADS_READY ... download_mode=live files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `GFS_NOMADS_WEATHER_PACKAGE_READY ... download_mode=live`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads_live\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
