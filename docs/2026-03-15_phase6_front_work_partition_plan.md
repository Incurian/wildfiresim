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
- this front-work partition slice is now the leading hotspot candidate

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [ ] Partition front work from interior burn-decay work
- [ ] Add focused regression coverage for the cheaper interior burn path
- [ ] Run build, test, and benchmark validation
- [ ] Record the observed timing and digest impact in docs
- [ ] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status as the slice moves
- update `MODEL_NOTES.md` if the interior burn-decay approximation lands
- update `docs/toolchain_and_determinism.md` if the slice lands and changes the preferred hotspot baseline

## Risks Or Open Questions

- if the edge/front classification is too narrow, the front can lag or under-spread
- the interior-cell intensity decay approximation must not leave cells burning forever or produce unstable oscillations
