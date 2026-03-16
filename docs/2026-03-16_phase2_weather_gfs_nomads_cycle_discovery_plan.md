# Phase 2 GFS NOMADS Cycle Discovery Plan

## Overview

This slice extends the existing GFS/NOMADS download adapter with bounded automatic cycle discovery while preserving the current manifest-driven runtime seam.

The repo now supports explicit-cycle GFS/NOMADS downloads, but the remaining weather gap on that provider path is automatic latest-cycle discovery. The bounded next step is to let the provider adapter resolve the latest publish-ready GFS cycle from official NOMADS directory listings, emit the same generated `wf_grib_weather_source_v1` manifest, and then reuse the existing GRIB plus raster-weather preparation path.

## Scope

Included:

- add a bounded latest-cycle selector to the existing `wf_gfs_nomads_weather_source_v1` manifest contract
- discover the latest publish-ready GFS cycle from NOMADS directory listings before issuing bounded filter downloads
- support repo-owned local listing fixtures so the discovery path can be validated deterministically without a live network dependency
- record the resolved cycle in emitted metadata and expose it through the managed wrapper output
- update repo docs and handoff notes so the remaining weather gap narrows from cycle discovery to broader provider coverage

Deferred:

- non-GFS provider discovery
- forecast-hour availability heuristics beyond the bounded cycle-publish checks needed for this workflow
- cache eviction or wider download-management policy
- "best cycle before timestamp" or more advanced scheduling rules

Excluded:

- runtime ingest changes
- direct runtime parsing of provider downloads
- broad weather-provider automation beyond the existing GFS/NOMADS path

## Design Decisions And Rationale

- Extend the existing provider adapter instead of adding another tool. The current GFS/NOMADS seam already owns cycle selection, download metadata, and generated GRIB manifest emission.
- Treat "latest available" as a manifest-level selector, not an implicit wall-clock heuristic hidden in the wrapper.
- Use official NOMADS HTTPS directory listings as the discovery source because they expose published date and cycle directories directly and can be mirrored locally for deterministic fixture-backed validation.
- Require a publish-ready GRIB signal in the `atmos/` listing before accepting a discovered cycle so the adapter does not race partially published directory creation.

## Implementation Details

- `tools/prepare_weather_gfs_nomads.py`: extend manifest parsing, official-listing discovery, local-listing fixture support, and emitted metadata
- `scripts/prepare_weather_gfs_nomads.ps1`: add bounded wrapper support for the latest-cycle selector and expose the resolved cycle in output
- `data/fixtures/weather_gfs_nomads_sample/`: add local directory-listing fixtures plus a latest-cycle source manifest for deterministic discovery validation
- `README.md`, `docs/landscape_weather_ingest.md`, `docs/toolchain_and_determinism.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, `AGENTS.md`: record the new cycle-discovery workflow and update the remaining weather gap

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads\Debug\ingest_sample\weather\weather.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle -UseLiveDownload -OutputDir out\prepared_weather_gfs_nomads_latest_live\Debug\ingest_sample`
- capture the exact resolved live cycle and verify the resulting package loads through `scripts\ingest_smoke.ps1`

## Current Status

- this slice is complete and validated locally

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Extend the GFS/NOMADS manifest and adapter with bounded latest-cycle discovery
- [x] Add deterministic listing fixtures and wrapper support
- [x] Validate fixture-backed and live latest-cycle paths
- [x] Update the repo docs and current handoff
- [ ] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `README.md` with the latest-cycle discovery workflow for the existing GFS/NOMADS adapter
- update `docs/landscape_weather_ingest.md` with the new manifest selector and listing-root behavior
- update `docs/toolchain_and_determinism.md` with fixture-backed and live cycle-discovery validation
- update `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, and `AGENTS.md` so the remaining weather gap stays accurate

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`: `GIS_DEPS_READY rasterio=1.4.4`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle`: `GFS_NOMADS_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260312 cycle_hour_utc=00 files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `GFS_NOMADS_WEATHER_PACKAGE_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260312 cycle_hour_utc=00`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
- fixture-backed metadata recorded `selector=latest_available`, `resolved_date_utc=20260312`, `resolved_hour_utc=00`, and `listing_root=E:\wildfiresim\data\fixtures\weather_gfs_nomads_sample\listings`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle -UseLiveDownload -OutputDir out\prepared_weather_gfs_nomads_latest_live\Debug\ingest_sample`: `GFS_NOMADS_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12 files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `GFS_NOMADS_WEATHER_PACKAGE_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads_latest_live\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
- live metadata recorded `selector=latest_available`, `resolved_date_utc=20260316`, `resolved_hour_utc=12`, and `listing_root=https://nomads.ncep.noaa.gov/pub/data/nccf/com/gfs/prod/`
