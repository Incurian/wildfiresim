# Phase 5 Gridded Weather Ingest Plan

## Overview

This slice extends the existing ingest seam from scalar weather timelines to bounded gridded weather keyframes. The goal is to let preprocessed weather rasters drive spatially varying wind, temperature, humidity, and precipitation without moving GIS parsing into the realtime loop.

The slice stays performance-first. All normalization still happens before simulation starts. The runtime weather sampling path remains the existing `WeatherTimeline` lookup.

## Scope

Included:

- add a repo-owned weather manifest format for gridded keyframes
- load per-keyframe Arc ASCII rasters for `wind_u_mps`, `wind_v_mps`, `temp_c`, `rh_pct`, and `precip_mmph`
- preserve the existing scalar CSV loader and add a convenience path that can load either scalar CSV or weather manifest input
- add checked-in gridded weather fixtures plus deterministic ingest coverage
- extend the ingest smoke path so gridded weather fixtures have a documented command-line validation flow

Deferred:

- NetCDF, GRIB, GeoTIFF, or direct operational weather-product parsing
- temporal interpolation or resampling beyond the current `WeatherTimeline` behavior
- automatic reprojection or alignment of weather rasters to landscape inputs
- compressed or sparse weather storage

Excluded:

- runtime weather streaming or hot-reload in the solver loop
- coupled atmosphere or plume feedback
- any ingest path that depends on external services or heavyweight GIS toolchains

## Design Decisions And Rationale

- Keep weather ingest preprocessed-data-first. The engine should still receive normalized `WeatherTimeline` frames, not raw GIS products.
- Use a line-based weather manifest plus a frame table so the format stays reviewable and easy to diff in-repo.
- Keep geometry strict. Weather rasters must match the landscape grid exactly; this slice should not hide misalignment problems.
- Preserve the scalar CSV path for simple fixtures and low-friction smoke usage.
- Add explicit smoke coverage for the new format so future ingest changes have a reproducible validation path outside unit tests.
- Add a checkpoint/commit item because this slice spans API, fixtures, docs, and tooling.

## Implementation Details

- `include/wf/ingest.hpp`, `src/ingest.cpp`: add weather manifest structures, parsing, raster loading, and the convenience load-from-path helper
- `docs/landscape_weather_ingest.md`: document the new weather manifest and frame-table contract
- `data/fixtures/ingest_sample/`: add checked-in gridded weather manifest and raster fixtures aligned to the existing landscape sample
- `tests/test_ingest.cpp`: add deterministic gridded-weather ingest coverage and an engine smoke over the new fixture path
- `tools/wf_ingest_smoke_main.cpp`, `scripts/ingest_smoke.ps1`: keep a documented smoke entrypoint for both scalar and gridded weather inputs
- `AGENTS.md`, `README.md`, `CODEX_HANDOVER.md`, `docs/toolchain_and_determinism.md`: update after validation if the slice lands

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- add deterministic tests for gridded-weather parsing, geometry enforcement, and timeline interpolation
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug`
- run the ingest smoke once on the existing scalar fixture and once on the new gridded weather fixture
- run `powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug` only if core runtime seams need a post-ingest sanity pass

## Current Status

- the Phase 5 active-tile-aware moisture slice is complete locally and committed at `fb2dde6`
- this gridded weather ingest slice is complete locally
- validation is complete for build, test, and both scalar plus gridded ingest smoke flows

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Add gridded weather manifest parsing and load-from-path convenience API
- [x] Add checked-in gridded weather fixtures and deterministic ingest coverage
- [x] Extend the ingest smoke path for the new weather format
- [x] Run build, test, and scalar plus gridded ingest smoke validation
- [x] Record ingest-contract and runtime notes in docs
- [x] Create a post-validation checkpoint commit for the completed slice

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather data\fixtures\ingest_sample\weather_gridded.manifest`
- scalar ingest smoke result:
  - `INGEST_SMOKE ... weather=...weather.csv ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=81d405f12b674029`
- gridded ingest smoke result:
  - `INGEST_SMOKE ... weather=...weather_gridded.manifest ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=81ab3321ce84a3af`
- deterministic ingest coverage now verifies:
  - scalar CSV interpolation still works
  - gridded weather manifest interpolation works on spatially varying fields
  - geometry mismatches are rejected
  - engine smoke runs on both scalar and gridded ingest paths

## Documentation Updates

- update `docs/landscape_weather_ingest.md` with the new weather manifest contract
- update `AGENTS.md` workstream and handoff status
- update `README.md` if the ingest workflow or smoke usage changes
- update `CODEX_HANDOVER.md` summary sections and next gate
- update `docs/toolchain_and_determinism.md` only if validation conventions or benchmark expectations materially change
