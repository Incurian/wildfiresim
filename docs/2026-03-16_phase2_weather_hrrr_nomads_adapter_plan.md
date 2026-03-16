# Phase 2 HRRR NOMADS Weather Adapter Plan

## Overview

This slice extends the weather-preparation pipeline with a second bounded provider adapter: NOAA NOMADS HRRR CONUS 2D forecasts.

The repo now supports GFS/NOMADS downloads plus latest-cycle discovery on top of the GRIB seam, but the next remaining weather gap is broader provider coverage. The bounded next step is to add an HRRR-specific source manifest, download or reuse bounded HRRR CONUS surface-forecast subsets, emit the same generated `wf_grib_weather_source_v1` manifest, and then reuse the existing GRIB plus raster-weather preparation path.

## Scope

Included:

- add a bounded HRRR NOMADS source-manifest format for CONUS 2D weather subsets
- support both explicit-cycle and latest-available cycle selection for hourly HRRR cycles
- add a Python provider adapter that downloads or reuses local HRRR subset GRIB files and emits a generated `wf_grib_weather_source_v1` manifest plus metadata JSON
- add a managed PowerShell wrapper for the HRRR workflow
- add checked-in HRRR GRIB subset and listing fixtures for deterministic local validation

Deferred:

- non-CONUS HRRR domains
- weather providers beyond GFS and HRRR
- richer forecast-hour scheduling or caching policy
- provider-agnostic refactors between the GFS and HRRR adapters

Excluded:

- runtime ingest changes
- direct runtime parsing of provider downloads
- broader weather-provider orchestration beyond this bounded HRRR path

## Design Decisions And Rationale

- Preserve the existing seams. The new provider adapter should emit `wf_grib_weather_source_v1`, then the existing GRIB adapter should emit `wf_raster_weather_source_v1`, and then the existing raster-weather tool should emit `wf_weather_manifest_v1`.
- Keep the first HRRR slice bounded to the official NOMADS HRRR 2D CONUS filter path because it exposes the same required near-surface fields already used by the engine.
- Mirror the GFS adapter contract where practical so operator-facing workflow stays consistent across providers.
- Use official HRRR product listings for latest-cycle discovery and repo-owned local listing mirrors for deterministic validation.

## Implementation Details

- `tools/prepare_weather_hrrr_nomads.py`: provider adapter for HRRR subset reuse/download, latest-cycle discovery, and generated GRIB manifest emission
- `scripts/prepare_weather_hrrr_nomads.ps1`: managed wrapper for the HRRR workflow
- `data/fixtures/weather_hrrr_nomads_sample/`: checked-in HRRR source-manifest, GRIB subset, and listing fixtures for deterministic validation
- `README.md`, `docs/landscape_weather_ingest.md`, `docs/toolchain_and_determinism.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, `AGENTS.md`: record the new provider workflow and narrow the remaining weather gap again

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_hrrr_nomads\Debug\ingest_sample\weather\weather.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle -UseLiveDownload -OutputDir out\prepared_weather_hrrr_nomads_latest_live\Debug\ingest_sample`
- capture the exact resolved live cycle and verify the resulting package loads through `scripts\ingest_smoke.ps1`

## Current Status

- this slice is complete and validated locally

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Implement the HRRR adapter and managed wrapper
- [x] Add checked-in HRRR GRIB subset and listing fixtures
- [x] Validate explicit-cycle and latest-cycle paths
- [x] Update the repo docs and current handoff
- [x] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `README.md` with the HRRR provider workflow
- update `docs/landscape_weather_ingest.md` with the HRRR manifest contract and generated GRIB seam
- update `docs/toolchain_and_determinism.md` with the managed HRRR validation path
- update `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, and `AGENTS.md` so the remaining weather gap stays accurate

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`: `GIS_DEPS_READY rasterio=1.4.4`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug`: `HRRR_NOMADS_READY ... download_mode=fixture cycle_selector=explicit cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `HRRR_NOMADS_WEATHER_PACKAGE_READY ... download_mode=fixture cycle_selector=explicit cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_hrrr_nomads\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
- explicit-cycle metadata recorded `selector=explicit`, `resolved_date_utc=20260316`, `resolved_hour_utc=12`, and `domain=conus`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle -OutputDir out\prepared_weather_hrrr_nomads_latest\Debug\ingest_sample`: `HRRR_NOMADS_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `HRRR_NOMADS_WEATHER_PACKAGE_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_hrrr_nomads_latest\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
- fixture-backed latest-cycle metadata recorded `selector=latest_available`, `resolved_date_utc=20260316`, `resolved_hour_utc=12`, `listing_root=E:\wildfiresim\data\fixtures\weather_hrrr_nomads_sample\listings`, and `domain=conus`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle -UseLiveDownload -OutputDir out\prepared_weather_hrrr_nomads_latest_live\Debug\ingest_sample`: `HRRR_NOMADS_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=17 domain=conus files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `HRRR_NOMADS_WEATHER_PACKAGE_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=17 domain=conus`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_hrrr_nomads_latest_live\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
- live metadata recorded `selector=latest_available`, `resolved_date_utc=20260316`, `resolved_hour_utc=17`, `listing_root=https://nomads.ncep.noaa.gov/pub/data/nccf/com/hrrr/prod/`, and `domain=conus`
