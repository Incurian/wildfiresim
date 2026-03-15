# Phase 6 In-Place Front Advance Revisit Plan

## Overview

The first in-place `advanceFront()` attempt was rejected before the front-work partition and CFL-sampling slices landed. This revisit retried the same storage rewrite on the new `ba64fee` baseline, where the remaining whole-grid copy tax looked more plausible. It was rejected again after benchmark review because the wall-clock still moved the wrong way even though runtime behavior stayed identical.

## Scope

Included:

- revisit the `advanceFront()` storage rewrite on the reduced-work baseline in an experiment branch state
- remove per-step whole-grid cloning if the same-cell write path now earns a measurable win
- keep the current front-work partition and CFL-sampling behavior intact
- re-measure `advance_front` and total runtime on the new baseline

Deferred:

- more changes to `computeStableDt()` or `reinitializePhi()`
- persistent per-step scratch buffers or allocator tuning beyond this rewrite
- exact digest preservation is already achieved here because the experiment matched the current digest

Excluded:

- ingest, bridge, Unreal, spotting, moisture, or overlay changes
- changes to command ordering or publication timing
- new spread-model approximations beyond the already-landed slices

## Design Decisions And Rationale

- Re-test previously rejected ideas after the dominant cost structure changes. The earlier in-place rewrite was measured against a different step profile.
- Keep the rewrite same-cell-local. The work item path is already structured around per-index updates, which made this a bounded storage change rather than another physics change.
- Use the same benchmark and test surfaces that rejected the first attempt so the comparison stays honest.
- Add an explicit checkpoint commit item because this was a kernel-facing performance slice.

## Implementation Details

- `src/engine.cpp`: the per-step `next_*` grid clones in `advanceFront()` were replaced with local next-value writes in the experiment and then reverted after the second benchmark rejection
- existing front-work tests and the full suite were sufficient; no extra test landed for this rejected revisit
- `docs/2026-03-16_phase6_inplace_front_advance_revisit_plan.md`: keep the rejection record and evidence
- `AGENTS.md`: record the rejection and the next hotspot gate

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`

## Current Status

- the CFL-sampling slice is committed at `ba64fee`
- this in-place revisit was trialed, benchmarked, and then reverted after review
- the next hotspot follow-up should be more structural than another storage rewrite

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Revisit and implement the in-place `advanceFront()` rewrite in an experiment branch state
- [x] Re-use existing regression coverage and full-suite validation
- [x] Run build, test, and benchmark validation
- [x] Record the observed `advance_front` timing and behavior impact in docs
- [x] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status when the slice moves or is rejected
- update `docs/toolchain_and_determinism.md` only if the slice lands and changes the preferred hotspot baseline

## Risks Or Open Questions

- if the same-cell write assumptions are still not enough to overcome memory-write overhead, this revisit will join the rejection record
- the landed front-work partition and CFL-sampling approximations mean the benchmark comparison must be made against `ba64fee`, not the older baselines

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`
- repeated benchmark summary from the experiment:
  - `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=7516.44 wall_ms_avg=7532.43 wall_ms_max=7548.42 digest=31d4d4945bd00bab`
- repeated phase samples from the experiment:
  - `BENCHMARK_PHASES scenario=interactive_medium ... build_front_work_ms≈535-536 stable_dt_ms≈1347-1349 advance_front_ms≈2819-2822 reinit_phi_ms≈2179-2191`

## Outcome

- digest stability was preserved, so the revisit did not introduce a correctness regression in the benchmarked scenario
- total wall-clock still regressed slightly compared with the `ba64fee` baseline, so the storage rewrite did not earn a landing even after the cost structure changed
- the change was reverted instead of landed
