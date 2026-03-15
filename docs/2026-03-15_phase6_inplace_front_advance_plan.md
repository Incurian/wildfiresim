# Phase 6 In-Place Front Advance Plan

## Overview

Phase timing showed `advance_front` as the largest single measured bucket in the `interactive_medium` benchmark. This slice attempted to remove the per-step whole-grid copy tax inside `advanceFront()` while preserving the current step semantics and digest stability. It was rejected after benchmark review because the measured runtime regressed instead of improving.

## Scope

Included:

- remove per-step whole-grid copies from `advanceFront()` in an experiment branch state
- update only the active-front indices in place when the step math already depends only on precomputed work-item data and same-cell state
- add focused regression coverage that exercises active front advancement semantics after the storage change
- re-run phase timing to confirm whether the `advance_front` bucket improves without digest drift

Deferred:

- `computeStableDt()` optimization
- `reinitializePhi()` optimization
- broader active-front candidate selection changes

Excluded:

- spread-physics changes
- spotting, moisture, overlay, ingest, bridge, or Unreal changes
- OpenMP policy changes

## Design Decisions And Rationale

- Keep the change narrow: this slice attacked the known full-grid copy cost inside `advanceFront()` instead of widening scope into front-selection or physics changes.
- Preserve the current precomputed work-item model. `advanceFront()` already receives frozen `phi0`, gradient magnitude, and normal vectors, which made same-index in-place updates feasible without changing the step order.
- Keep behavior deterministic. The experiment included regression coverage plus digest checks so the landing decision was driven by measured performance, not uncertainty about correctness.
- Add an explicit checkpoint/commit item because this was a kernel-facing performance slice.

## Implementation Details

- `src/engine.cpp`: experimental direct indexed writes in `advanceFront()` were trialed and then reverted after benchmark regression
- `include/wf/engine.hpp`: no change landed
- `tests/test_engine_front_advance.cpp`: exploratory regression coverage was trialed alongside the experiment and then reverted with the kernel change
- `docs/2026-03-15_phase6_inplace_front_advance_plan.md`: keep the rejection record and evidence
- `AGENTS.md`: record the rejection and the next hotspot gate

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`

## Current Status

- phase timing instrumentation landed at `ac46dd9`
- this in-place `advanceFront()` update was trialed, benchmarked twice, and rejected
- the runtime and test graph were reverted to the `ac46dd9` baseline after the regression was confirmed

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Remove whole-grid cloning from `advanceFront()` in an experiment branch state
- [x] Add targeted regression coverage for the updated front-advance path in the experiment
- [x] Run build, test, and benchmark validation
- [x] Record the observed `advance_front` timing change in docs
- [ ] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status when the slice moves or is rejected
- update `docs/toolchain_and_determinism.md` with the new measured benchmark and phase timing snapshot only if the slice lands

## Risks Or Open Questions

- the current OpenMP loop assumes each work item maps to a unique cell index; if that assumption becomes false, the in-place path would need a different write strategy
- direct writes must not accidentally read mutated per-cell state from earlier iterations in the same step

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`
- repeated benchmark summaries from the experiment:
  - `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=11387.64 wall_ms_avg=11419.53 wall_ms_max=11451.41 digest=d47c2039e4d8e966`
  - `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=11440.79 wall_ms_avg=11458.52 wall_ms_max=11476.25 digest=d47c2039e4d8e966`
- repeated phase samples from the experiment:
  - `BENCHMARK_PHASES scenario=interactive_medium ... stable_dt_ms≈3831-3841 advance_front_ms≈4006-4028 reinit_phi_ms≈2351-2375`
  - `BENCHMARK_PHASES scenario=interactive_medium ... stable_dt_ms≈3840-3848 advance_front_ms≈4025-4039 reinit_phi_ms≈2345-2387`

## Outcome

- digest stability was preserved, so the experiment did not introduce a correctness regression in the benchmarked scenario
- the measured wall-clock and `advance_front` timing both regressed compared with the pre-slice baseline from `ac46dd9`
- the change was reverted instead of landed
