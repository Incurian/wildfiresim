# Phase 6 Bounded Phi Reinitialization Plan

## Overview

Phase timing shows `reinitializePhi()` as one of the three dominant `interactive_medium` buckets, and unlike the rejected in-place `advanceFront()` rewrite, the current reinit cost is visibly dominated by a full-domain sweep plus full-domain Dijkstra propagation every interval. This slice keeps full-domain reinit for initialization and large-coverage cases, but bounds the periodic reinit path to the active fire region plus pending ignition hints.

## Scope

Included:

- add a bounded periodic `reinitializePhi()` path driven by active tiles plus pending active-tile hints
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

- Bound the work spatially before changing the algorithm. The current Dijkstra path is simple and already validated; limiting its region is lower risk than swapping in a new distance-transform method.
- Include `pending_active_tile_hints_` in the selected region so delayed/remote ignitions remain covered even when `active_tiles_` has not been rebuilt yet for the new location.
- Keep a full-domain fallback for initialization and large selected regions so the bounded path does not add overhead when the fire already spans most of the grid.
- Add an explicit checkpoint commit item because this is another kernel-facing performance slice.

## Implementation Details

- `include/wf/engine.hpp`, `src/engine.cpp`: add helper(s) to select the bounded reinit region and update `reinitializePhi()` to use a bounded path with a full-domain fallback
- `tests/test_engine_active_tiles.cpp` or a new focused test: extend coverage if needed for remote-hint and delayed-ignition semantics under the bounded reinit path
- `docs/2026-03-15_phase6_bounded_phi_reinit_plan.md`: keep checklist and evidence current
- `AGENTS.md`, `docs/toolchain_and_determinism.md`: record the landed slice and benchmark impact if it earns a landing

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`

## Current Status

- phase timing instrumentation is committed at `ac46dd9`
- the in-place `advanceFront()` follow-up was rejected after repeated benchmark regression
- this bounded `reinitializePhi()` slice is now the leading hotspot candidate

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [ ] Add bounded reinit-region selection with full-domain fallback
- [ ] Update `reinitializePhi()` to use the bounded path
- [ ] Add or extend regression coverage if the new region selection needs a dedicated seam
- [ ] Run build, test, and benchmark validation
- [ ] Record the observed `reinit_phi` timing change in docs
- [ ] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status as the slice moves
- update `docs/toolchain_and_determinism.md` if the slice lands and changes the preferred hotspot baseline

## Risks Or Open Questions

- if the bounded region is too tight, the signed-distance field could go stale around newly active tiles or delayed ignitions
- if the selected region approaches the whole grid, the bounded path should avoid adding extra bookkeeping overhead compared with the old full-domain path
