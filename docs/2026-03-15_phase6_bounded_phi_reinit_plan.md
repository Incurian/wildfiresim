# Phase 6 Bounded Phi Reinitialization Plan

## Overview

Phase timing showed `reinitializePhi()` as one of the three dominant `interactive_medium` buckets, and this slice attempted to keep full-domain reinit for initialization and large-coverage cases while bounding the periodic reinit path to the active fire region plus pending ignition hints. It was rejected after benchmark review because the measured `reinit_phi` bucket and total wall-clock both regressed instead of improving.

## Scope

Included:

- add a bounded periodic `reinitializePhi()` path driven by active tiles plus pending active-tile hints in an experiment branch state
- keep full-domain reinit for initialization and near-full-grid fallback cases
- preserve current signed-distance semantics inside the selected reinit region and leave far-field cells untouched
- validate benchmark digest stability and re-measure the `reinit_phi` bucket

Deferred:

- `computeStableDt()` optimization
- changes to active-front work-item selection
- mathematically exact sparse distance transforms over arbitrary disconnected regions

Excluded:

- spread-physics changes
- spotting, moisture, overlay, ingest, bridge, or Unreal changes
- changing when reinit is scheduled

## Design Decisions And Rationale

- Bound the work spatially before changing the algorithm. The current Dijkstra path is simple and already validated; limiting its region was lower risk than swapping in a new distance-transform method.
- Include `pending_active_tile_hints_` in the selected region so delayed/remote ignitions remain covered even when `active_tiles_` has not been rebuilt yet for the new location.
- Keep a full-domain fallback for initialization and large selected regions so the bounded path would not add overhead when the fire already spanned most of the grid.
- Add an explicit checkpoint commit item because this was a kernel-facing performance slice.

## Implementation Details

- `include/wf/engine.hpp`, `src/engine.cpp`: experimental helper(s) selected a bounded reinit region and updated `reinitializePhi()` to use a bounded path with a full-domain fallback; those code changes were reverted after benchmark regression
- existing tests already covered delayed ignition and smoke progression; no extra test landed for this rejected slice
- `docs/2026-03-15_phase6_bounded_phi_reinit_plan.md`: keep the rejection record and evidence
- `AGENTS.md`: record the rejection and the next hotspot gate

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`

## Current Status

- phase timing instrumentation is committed at `ac46dd9`
- the in-place `advanceFront()` follow-up was already rejected before this slice
- this bounded `reinitializePhi()` slice was trialed, benchmarked, and then reverted after the regression was confirmed

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Add bounded reinit-region selection with full-domain fallback in an experiment branch state
- [x] Update `reinitializePhi()` to use the bounded path in the experiment
- [x] Re-run build, test, and benchmark validation
- [x] Record the observed `reinit_phi` timing change in docs
- [ ] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status when the slice moves or is rejected
- update `docs/toolchain_and_determinism.md` only if the slice lands

## Risks Or Open Questions

- if the bounded region is too tight, the signed-distance field could go stale around newly active tiles or delayed ignitions
- if the selected region approaches the whole grid, the bounded path should avoid adding extra bookkeeping overhead compared with the old full-domain path

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`
- benchmark summary from the experiment:
  - `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=11682.06 wall_ms_avg=11684.75 wall_ms_max=11687.43 digest=d47c2039e4d8e966`
- phase samples from the experiment:
  - `BENCHMARK_PHASES scenario=interactive_medium ... stable_dt_ms≈3829-3831 advance_front_ms≈4061-4064 reinit_phi_ms≈2554-2561`

## Outcome

- digest stability was preserved, so the experiment did not introduce a correctness regression in the benchmarked scenario
- the measured wall-clock and `reinit_phi` timing both regressed compared with the `ac46dd9` baseline
- the change was reverted instead of landed
