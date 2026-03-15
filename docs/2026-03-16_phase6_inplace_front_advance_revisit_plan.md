# Phase 6 In-Place Front Advance Revisit Plan

## Overview

The first in-place `advanceFront()` attempt was rejected before the front-work partition and CFL-sampling slices landed. Now that those slices have reduced the spread-solve cost, `advance_front` is once again the largest measured bucket, and the remaining whole-grid copy tax is more likely to matter. This slice revisits the in-place storage rewrite on the new `ba64fee` baseline instead of assuming the earlier rejection still applies unchanged.

## Scope

Included:

- revisit the `advanceFront()` storage rewrite on the reduced-work baseline
- remove per-step whole-grid cloning if the same-cell write path now earns a measurable win
- keep the current front-work partition and CFL-sampling behavior intact
- re-measure `advance_front` and total runtime on the new baseline

Deferred:

- more changes to `computeStableDt()` or `reinitializePhi()`
- persistent per-step scratch buffers or allocator tuning beyond this rewrite
- exact digest preservation

Excluded:

- ingest, bridge, Unreal, spotting, moisture, or overlay changes
- changes to command ordering or publication timing
- new spread-model approximations beyond the already-landed slices

## Design Decisions And Rationale

- Re-test previously rejected ideas after the dominant cost structure changes. The earlier in-place rewrite was measured against a different step profile.
- Keep the rewrite same-cell-local. The work item path is already structured around per-index updates, which makes this a bounded storage change rather than another physics change.
- Use the same benchmark and test surfaces that rejected the first attempt so the comparison stays honest.
- Add an explicit checkpoint commit item because this is a kernel-facing performance slice.

## Implementation Details

- `src/engine.cpp`: revisit the per-step `next_*` grid clones in `advanceFront()` and replace them with local next-value writes if the reduced-work baseline makes that profitable
- `tests/`: add or restore focused coverage only if the in-place path needs a dedicated seam beyond the existing front-work tests
- `docs/2026-03-16_phase6_inplace_front_advance_revisit_plan.md`: keep checklist and evidence current
- `AGENTS.md`, `docs/toolchain_and_determinism.md`: record the landed slice or rejection evidence

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`

## Current Status

- the CFL-sampling slice is committed at `ba64fee`
- the original in-place `advanceFront()` follow-up was rejected on an older baseline
- this revisit is now the leading hotspot candidate on the current runtime

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [ ] Revisit and, if still warranted, implement the in-place `advanceFront()` rewrite on the new baseline
- [ ] Add or restore focused regression coverage if needed
- [ ] Run build, test, and benchmark validation
- [ ] Record the observed `advance_front` timing and behavior impact in docs
- [ ] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status as the slice moves
- update `docs/toolchain_and_determinism.md` if the slice lands and changes the preferred hotspot baseline

## Risks Or Open Questions

- if the same-cell write assumptions are still not enough to overcome memory-write overhead, this revisit will join the rejection record
- the landed front-work partition and CFL-sampling approximations mean the benchmark comparison must be made against `ba64fee`, not the older `ac46dd9` baseline
