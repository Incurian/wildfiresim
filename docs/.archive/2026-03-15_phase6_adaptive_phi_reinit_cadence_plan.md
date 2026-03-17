# Phase 6 Adaptive Phi Reinit Cadence Plan

## Overview

After the front-work partition slice, `reinitializePhi()` was still a major measured bucket, and this slice attempted to keep the existing full-domain reinit algorithm while changing only when it runs: reinitialize after enough front movement has accumulated, not just because a fixed wall-clock interval elapsed. It was rejected after benchmark review because the lower `reinit_phi` cost was offset by broader front work and a slightly worse overall runtime.

## Scope

Included:

- track accumulated front travel between phi reinitializations in an experiment branch state
- gate periodic `reinitializePhi()` on both elapsed time and accumulated front movement
- keep initialization and perimeter import behavior unchanged
- re-measure the `reinit_phi` bucket and overall benchmark cost on the `070347d` baseline

Deferred:

- another spatially bounded reinit attempt
- new distance-transform algorithms
- further `computeStableDt()` or `advanceFront()` changes

Excluded:

- ingest, bridge, Unreal, spotting, moisture, or overlay changes
- changes to command ordering or publication timing
- changes to the signed-distance algorithm itself

## Design Decisions And Rationale

- Preserve the validated reinit implementation. The last bounded rewrite failed because extra region-selection overhead outweighed the saved propagation work.
- Use front movement, not raw time alone, as the trigger. If the front barely moved, a fresh signed-distance rebuild is lower value.
- Keep a time-based floor in the decision so the field does not drift forever during slow but non-zero motion.
- Add an explicit checkpoint commit item because this changes the runtime cadence of a core solver maintenance step.

## Implementation Details

- `include/wf/engine.hpp`, `src/engine.cpp`: experimental state tracked accumulated front travel since the last reinit, computed it during the step, and gated `reinitializePhi()` on the new cadence rule; those code changes were reverted after the regression was confirmed
- existing tests already covered smoke and front-work behavior; no extra test landed for this rejected slice
- `docs/2026-03-15_phase6_adaptive_phi_reinit_cadence_plan.md`: keep the rejection record and evidence
- `AGENTS.md`: record the rejection and the next hotspot gate

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`

## Current Status

- the front-work partition slice is committed at `070347d`
- this adaptive reinit cadence slice was trialed, benchmarked, and then reverted after review
- the next hotspot follow-up should target `computeStableDt()` more directly

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Add accumulated-front-travel bookkeeping in an experiment branch state
- [x] Gate periodic `reinitializePhi()` on the new cadence rule in the experiment
- [x] Run build, test, and benchmark validation
- [x] Record the observed `reinit_phi` timing and behavior impact in docs
- [x] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status when the slice moves or is rejected
- update `MODEL_NOTES.md` only if the cadence change lands as a lasting approximation
- update `docs/toolchain_and_determinism.md` only if the slice lands and changes the preferred hotspot baseline

## Risks Or Open Questions

- if the travel threshold is too high, `phi` could drift enough to harm front classification before reinit catches up
- if the time floor is too strict, the slice may not save enough work to matter

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`
- repeated benchmark summary from the experiment:
  - `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=8773.70 wall_ms_avg=8847.36 wall_ms_max=8921.02 digest=e9890958bbcdb866`
- repeated phase samples from the experiment:
  - `BENCHMARK_PHASES scenario=interactive_medium ... build_front_work_ms≈535-547 stable_dt_ms≈2672-2718 advance_front_ms≈2859-2900 reinit_phi_ms≈2065-2095`

## Outcome

- the cadence gate reduced `reinit_phi`, but the broader front/step work offset the saving
- total wall-clock regressed slightly compared with the `070347d` baseline, so the slice did not earn a landing
- the change was reverted instead of landed
