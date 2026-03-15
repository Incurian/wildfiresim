# Phase 2 Landscape And Weather Ingest Plan

## Overview

This slice adds a reproducible offline/load-time ingest path for LANDFIRE-style landscape layers and weather timelines without pushing parsing work into the solver. The target is engine-native `LandscapeStatic` and `WeatherTimeline` objects with checked-in sample fixtures, importer validation, and a dedicated ingest smoke path.

This phase is intentionally bounded. It does not attempt raw GeoTIFF parsing, reprojection, or operational weather products inside the runtime. Instead, it standardizes a repo-owned ingest contract around aligned Arc ASCII raster exports plus a simple weather CSV, which fits the repo's current zero-extra-dependency constraint and the project's realtime guardrails.

## Scope

Included:

- add a public ingest API that loads landscape inputs into `LandscapeStatic`
- support aligned Arc ASCII rasters for fuel, elevation, canopy, and optional burnable-mask layers
- support either direct slope-component rasters, slope/aspect rasters, or slope derivation from elevation
- add scalar weather-timeline CSV ingest into the existing `WeatherTimeline` model
- define a simple line-based landscape manifest format with explicit scale factors and validation rules
- check in sample landscape/weather fixtures for importer validation
- add importer-focused tests and a dedicated ingest smoke executable/script
- document the supported ingest contract, normalization rules, and current limitations

Deferred:

- raw GeoTIFF parsing or reprojection inside this repo
- multi-file gridded weather field ingestion beyond scalar timeline replication
- LANDFIRE download automation or external data-service integration
- messaging, Unreal, or calibration work
- large-scale ingest performance tuning beyond ensuring parsing stays out of the timestep loop

Excluded:

- operational fire-perimeter ingest
- historical incident validation
- protocol or client work
- broad runtime-kernel tuning unrelated to ingest

## Design Decisions And Rationale

- Use Arc ASCII rasters as the repo-owned interchange point because they are easy to validate, diff, and parse without introducing heavy geospatial dependencies.
- Keep ingest at load time only. The runtime should consume engine-native grids after normalization, not interpret GIS formats per step.
- Use an explicit landscape manifest with scale factors so layer units remain visible instead of being buried in code.
- Support multiple slope-input paths because real preprocessing pipelines vary: some exports already have slope/aspect, some only have elevation, and some can produce direct gradient components.
- Derive burnable mask from standard fuel IDs when a mask raster is absent so sample and preprocessed landscapes do not require redundant layers.
- Start weather ingest with a scalar timeline CSV replicated over the imported domain. That is enough to exercise the current weather interpolation seam and keeps the phase bounded.

## Implementation Details

- `include/wf/ingest.hpp`, `src/ingest.cpp`: Arc ASCII parsing, manifest parsing, normalization, landscape construction, and weather CSV ingest
- `tools/wf_ingest_smoke_main.cpp`: dedicated ingest smoke executable
- `scripts/ingest_smoke.ps1`: managed entrypoint for the ingest smoke path
- `tests/test_ingest.cpp`: importer validation and imported-landscape engine smoke coverage
- `data/fixtures/ingest_sample/`: checked-in Arc ASCII rasters, manifests, and weather CSV
- `README.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `AGENTS.md`: update project status and workflow docs
- `docs/landscape_weather_ingest.md`: document the manifest schema, supported layer mappings, and current limitations
- `docs/toolchain_and_determinism.md`: record the ingest smoke validation path and post-Phase-2 benchmark snapshot if runtime behavior changes

## Testing Strategy

- run the managed configure/build/test workflow from earlier phases
- add importer tests for geometry, scaling, burnable-mask derivation, slope handling, and weather interpolation
- run `scripts\ingest_smoke.ps1 -Configuration Debug` against the checked-in sample fixture
- keep `scripts\smoke_demo.ps1 -Configuration Debug` green to confirm no runtime regression on the synthetic path
- run `scripts\benchmark.ps1 -Configuration Debug` to confirm the ingest additions do not materially change the runtime baseline

## Current Status

- Phase 1 verified fuel catalog work is complete locally
- Phase 2 is complete locally
- the repo now has a manifest-driven Arc ASCII landscape ingest path, scalar weather CSV loading, checked-in sample fixtures, importer tests, and a managed ingest smoke surface

## Validation Evidence

Observed locally on March 15, 2026:

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`

Key outputs:

- ingest smoke: `INGEST_SMOKE ... sim_time_s=120 ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=3761b7090ced4dcf`
- `small_smoke`: about `1276.92 ms`, digest `14688a2a8bdc2311`
- `interactive_medium`: about `12738.61 ms`, digest `184bc6ccc283ae3e`
- `acreage_stress`: about `30733.62 ms`, digest `ac7189d516a7e267`

Interpretation:

- the ingest slice is load-time only, so the synthetic benchmark digests correctly stayed identical to the Phase 1 verified-catalog baseline
- runtime wall-clock stayed in the same band as the Phase 1 baseline, which is the intended performance outcome for this slice

## Open Questions

- whether a later phase should accept raw GeoTIFFs directly or keep this repo focused on preprocessed raster exports
- whether gridded weather rasters should be added in Phase 2.x or deferred to a later ingest expansion

## Implementation Checklist

- [x] Create the focused Phase 2 plan
- [x] Add the ingest API and manifest parser
- [x] Add checked-in sample landscape/weather fixtures
- [x] Add importer tests and imported-landscape engine smoke coverage
- [x] Add the dedicated ingest smoke executable/script
- [x] Update docs for the ingest contract and sample workflow
- [x] Run configure/build/test/ingest-smoke/demo-smoke/benchmark validation
- [x] Update handoff and toolchain notes for the Phase 2 baseline

## Documentation Updates

- add `docs/landscape_weather_ingest.md`
- update `README.md` with the ingest workflow
- update `MODEL_NOTES.md` to mention the new ingest contract
- update `CODEX_HANDOVER.md` summary sections for the new importer surfaces
- update `AGENTS.md` workstream and handoff pointers
- update `docs/toolchain_and_determinism.md` with the ingest smoke path and benchmark snapshot
