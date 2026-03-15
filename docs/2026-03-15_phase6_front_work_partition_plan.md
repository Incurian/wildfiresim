# Phase 6 Front Work Partition Plan

## Overview

The measured hotspot profile still says the main cost is paying full spread-rate work for too many cells. `buildActiveFrontWorkItems()`, `computeStableDt()`, and `advanceFront()` currently treat all burning cells in active tiles as if they need the same expensive spread solve as true front cells. This slice partitions front propagation from cheap interior burn decay so only near-front or edge-burning cells pay the full spread-cost path.

## Scope

Included:

- distinguish front-propagation cells from interior burning cells during active-work construction
- use the full spread solve only for near-front or edge-burning cells
- update interior burning cells with a cheaper burn-fraction and intensity-decay path
- re-measure `build_front_work`, `stable_dt`, and `advance_front` with the benchmark harness

Deferred:

- exact interior-cell intensity recomputation that preserves the old digest bit-for-bit
- further `computeStableDt()` sampling or caching ideas
- `reinitializePhi()` schedule changes

Excluded:

- ingest, bridge, Unreal, spotting, moisture, or overlay changes
- changes to command ordering or publication timing
- replacing the core spread model

## Design Decisions And Rationale

- Attack the dominant cost structurally. The evidence now points to “too many cells pay `computeSpread()`” as a better target than storage rewrites or bounded reinit bookkeeping.
- Keep front behavior exact where it matters: cells near the front and burning edge cells still use the existing spread solve and phi update path.
- Accept a bounded approximation for interior burning cells: once a cell is well inside the burned region, burn-fraction progression matters more than re-solving local spread every step.
- Add an explicit checkpoint commit item because this slice changes the hot-path step model.

## Implementation Details

- `include/wf/engine.hpp`, `src/engine.cpp`: extend the active work item model with enough metadata to distinguish front-spread work from interior burn-decay work, update `buildActiveFrontWorkItems()`, `computeStableDt()`, and `advanceFront()` accordingly
- `tests/test_engine_front_work.cpp`: add focused coverage that interior burning cells still progress toward burnout under the cheaper path
- `docs/2026-03-15_phase6_front_work_partition_plan.md`: keep checklist and evidence current
- `AGENTS.md`, `MODEL_NOTES.md`, `docs/toolchain_and_determinism.md`: record the landed slice and its performance/approximation impact if it earns a landing

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`

## Current Status

- phase timing instrumentation is committed at `ac46dd9`
- the in-place `advanceFront()` and bounded `reinitializePhi()` follow-ups were both rejected after benchmark review
- this front-work partition slice is implemented and validated locally

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Partition front work from interior burn-decay work
- [x] Add focused regression coverage for the cheaper interior burn path
- [x] Run build, test, and benchmark validation
- [x] Record the observed timing and digest impact in docs
- [x] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status as the slice moves
- update `MODEL_NOTES.md` if the interior burn-decay approximation lands
- update `docs/toolchain_and_determinism.md` if the slice lands and changes the preferred hotspot baseline

## Risks Or Open Questions

- if the edge/front classification is too narrow, the front can lag or under-spread
- the interior-cell intensity decay approximation must not leave cells burning forever or produce unstable oscillations

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- observed benchmark summaries:
  - repeated `interactive_medium`: `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=8693.52 wall_ms_avg=8729.49 wall_ms_max=8765.47 digest=440d6ae5947862ef`
  - `small_smoke`: about `1102.94 ms`, digest `1497ab527cd79691`
  - `interactive_medium`: about `8923.04 ms`, digest `440d6ae5947862ef`
  - `acreage_stress`: about `24277.51 ms`, digest `bc061e3e4de1d55e`
- observed phase samples from repeated `interactive_medium`:
  - `build_front_work_ms≈515-516`
  - `stable_dt_ms≈2556-2569`
  - `advance_front_ms≈2780-2798`
  - `reinit_phi_ms≈2206-2244`

## Outcome

- the slice earned a clear performance win in the dominant hotspot area: `interactive_medium` dropped from the `ac46dd9` baseline of about `11236.70 ms` average to about `8729.49 ms` average in repeated runs
- the cheaper interior burn-decay path intentionally changes runtime behavior, so digest and summary changes are expected and are not treated as regressions for this slice
- the smoke demo, full test suite, and full benchmark set all completed successfully after the change
