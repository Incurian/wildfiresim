# Phase 1 Verified Fuel Catalog And Data Provenance Plan

## Overview

This slice replaces the old approximate FBFM40-compatible catalog with a checked-in Scott/Burgan source table, explicit provenance notes, dense ID lookup, and regression coverage that proves the runtime is using the verified source-backed fields it claims to use.

Phase 1 is intentionally narrow. It upgrades the canonical fuel inputs and makes the heuristic boundary explicit, but it does not turn into a broader ingest, messaging, Unreal, or calibration phase.

## Scope

Included:

- choose and pin a canonical Scott/Burgan standard fuel model source package for the repo
- check in a reviewed canonical data representation with source citation and provenance notes
- replace the approximate table in `src/fuel.cpp` with verified standard values for the fields that exist in the source
- support the standard Scott/Burgan burnable IDs plus the standard nonburnable IDs used by Behave/FARSITE-style tooling
- preserve and document the repo-local `0` nonburnable alias used by current fixtures
- separate source-backed fields from project heuristic/runtime-extension fields in code and docs
- keep `FuelCatalog` usage stable while changing storage to dense ID lookup
- add catalog tests for completeness, csv/runtime consistency, and alias behavior
- update model, toolchain, and handoff docs to reflect the verified catalog state

Deferred:

- LANDFIRE importer mapping from raw rasters into the verified catalog
- historical spotting or suppression calibration work
- broader fuel-model API redesign beyond what is needed to clarify provenance and storage
- moisture, spread, crown, or spotting algorithm changes unrelated to the catalog replacement
- messaging, bridge runtime, or Unreal work

Excluded:

- historical incident validation
- real-data ingest pipelines
- Unreal client or protocol work
- ensemble or planning backends
- broad performance tuning outside catalog-storage and lookup concerns

## Design Decisions And Rationale

- Keep the canonical source of truth in a checked-in CSV so the table remains auditable.
- Keep the runtime on a compiled representation rather than parsing the CSV at startup.
- Preserve current engine call sites by replacing the catalog implementation under the existing `FuelCatalog` seam.
- Use dense ID indexing instead of `unordered_map` because the supported ID space is small and the lookup is hot.
- Preserve `0` as a documented repo-local alias to `99 / NB9` so current fixtures and smoke scenarios do not need an ingest rewrite in this phase.
- Keep project heuristic extension fields explicit. Verified source data should not be hidden behind undocumented runtime tuning.
- Treat large-scenario wall-clock regression as a review gate, not a silent acceptance. Phase 1 may slightly change runtime cost because the verified catalog changes the actual fire behavior.

## Implementation Details

- `data/fuel/scott_burgan_40_verified.csv`: canonical checked-in Scott/Burgan source table used for provenance and tests
- `docs/fuel_catalog_provenance.md`: source citation, field mapping, transform notes, and alias behavior
- `include/wf/fuel.hpp`: dense ID lookup storage plus the new verified-catalog factory
- `src/fuel.cpp`: compiled Scott/Burgan mirror, dense lookup, nonburnable alias, and explicit project extension defaults
- `tests/test_fuel_catalog.cpp`: completeness, csv/runtime consistency, and alias checks
- `tests/test_engine_smoke.cpp`: updated to load the verified catalog entrypoint explicitly
- `tests/test_validation.cpp`: updated to load the verified catalog entrypoint explicitly
- `tools/wf_benchmark_main.cpp`, `examples/demo_main.cpp`, `src/engine.cpp`: updated to load the verified catalog entrypoint explicitly
- `README.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `AGENTS.md`, `docs/toolchain_and_determinism.md`: updated to document the new source of truth and residuals

## Testing Strategy

- run the managed configure/build/test workflow from Phase 0
- keep the smoke demo green on the verified table
- compare benchmark wall clock against the Phase 0 baseline
- record the new benchmark digests because the verified catalog changes the simulation outcome
- treat the large-scenario runtime delta as an explicit review item if it remains above the old baseline

## Current Status

- Phase 0 is complete and committed through `afe14f7`
- Phase 1 implementation is complete locally in the worktree
- the runtime now uses a verified Scott/Burgan-backed catalog rather than the old approximate table

## Validation Evidence

Managed workflow used:

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`

Observed Phase 1 benchmark snapshot in this environment:

- `small_smoke`: about `1359.56 ms`, digest `14688a2a8bdc2311`
- `interactive_medium`: about `13380.75 ms`, digest `184bc6ccc283ae3e`
- `acreage_stress`: about `32292.70 ms`, digest `ac7189d516a7e267`

Repeated `acreage_stress` samples with the same digest landed at roughly `31201.30 ms` to `32292.70 ms`.

## Residuals And Open Questions

- The large acreage benchmark still runs above the old Phase 0 wall-clock baseline because the verified inputs drive a somewhat larger long-run active footprint in the current runtime.
- Several runtime fuel fields remain heuristic extensions and should be revisited during later calibration/performance phases rather than being mislabeled as standard inputs.
- Full nonburnable-ID treatment in imported landscapes should be revisited in Phase 2 ingest work instead of relying indefinitely on the local `0` alias.

## Implementation Checklist

- [x] Create the focused Phase 1 plan
- [x] Check in the canonical verified fuel data source and provenance doc
- [x] Replace the approximate runtime catalog with verified standard values
- [x] Clarify source-backed versus heuristic runtime fuel fields in code and docs
- [x] Add completeness, csv/runtime consistency, and alias tests for the verified catalog
- [x] Run smoke and benchmark validation against the Phase 0 baseline
- [x] Record the new digest and benchmark baselines
- [x] Update handoff and model docs to reflect the verified catalog status

## Documentation Updates

- added `docs/fuel_catalog_provenance.md`
- updated `README.md` with the verified catalog status and source-of-truth pointers
- updated `MODEL_NOTES.md` to distinguish standard-source fields from remaining heuristics
- updated `CODEX_HANDOVER.md` summary sections to reflect the verified catalog state
- updated `AGENTS.md` workstream and handoff pointers
- updated `docs/toolchain_and_determinism.md` with the Phase 1 benchmark snapshot and residual note
