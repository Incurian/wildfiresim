# Phase 6 Adaptive Phi Reinit Cadence Plan

## Overview

After the front-work partition slice, `reinitializePhi()` is still a major measured bucket, but the previous bounded-region rewrite added bookkeeping overhead and lost. This slice instead keeps the existing full-domain reinit algorithm and changes only when it runs: reinitialize after enough front movement has accumulated, not just because a fixed wall-clock interval elapsed.

## Scope

Included:

- track accumulated front travel between phi reinitializations
- gate periodic `reinitializePhi()` on both elapsed time and accumulated front movement
- keep initialization and perimeter import behavior unchanged
- re-measure the `reinit_phi` bucket and overall benchmark cost on the new `070347d` baseline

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
- Keep a time-based floor in the decision so we do not let the field drift forever during slow but non-zero motion.
- Add an explicit checkpoint commit item because this changes the runtime cadence of a core solver maintenance step.

## Implementation Details

- `include/wf/engine.hpp`, `src/engine.cpp`: add state for accumulated front travel since the last reinit, compute/update it during the step, and gate `reinitializePhi()` on the new cadence rule
- `tests/`: add focused coverage only if the cadence rule needs a deterministic seam beyond the existing smoke/active-tile/front-work coverage
- `docs/2026-03-15_phase6_adaptive_phi_reinit_cadence_plan.md`: keep checklist and evidence current
- `AGENTS.md`, `MODEL_NOTES.md`, `docs/toolchain_and_determinism.md`: record the landed slice and its approximation/performance impact if it earns a landing

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`

## Current Status

- the front-work partition slice is committed at `070347d`
- the new repeated `interactive_medium` phase sample is `build_front_work_ms≈515-516`, `stable_dt_ms≈2556-2569`, `advance_front_ms≈2780-2798`, `reinit_phi_ms≈2206-2244`
- this adaptive reinit cadence slice is now the leading follow-up candidate

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [ ] Add accumulated-front-travel bookkeeping
- [ ] Gate periodic `reinitializePhi()` on the new cadence rule
- [ ] Run build, test, and benchmark validation
- [ ] Record the observed `reinit_phi` timing and behavior impact in docs
- [ ] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status as the slice moves
- update `MODEL_NOTES.md` if the cadence change lands as a lasting approximation
- update `docs/toolchain_and_determinism.md` if the slice lands and changes the preferred hotspot baseline

## Risks Or Open Questions

- if the travel threshold is too high, `phi` could drift enough to harm front classification before reinit catches up
- if the time floor is too strict, the slice may not save enough work to matter
