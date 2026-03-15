# Phase 6 Chamfer Phi Reinit Plan

## Overview

The remaining `reinitializePhi()` cost was large enough that another cadence or region-selection heuristic looked less attractive than changing the rebuild algorithm itself. This slice replaced the priority-queue distance rebuild with a deterministic chamfer-style sweep. It was rejected after benchmark review because the lower `reinit_phi` cost still did not offset the extra work it created elsewhere in the step.

## Scope

Included:

- replace the priority-queue `reinitializePhi()` propagation with an approximate chamfer-style distance sweep in an experiment branch state
- preserve the current interface detection and inside/outside sign handling
- keep the approximation deterministic
- re-measure `reinit_phi` and overall runtime on the `ba64fee` baseline

Deferred:

- exact Euclidean signed-distance restoration
- further `advanceFront()` or `computeStableDt()` changes
- bounded-region reinit bookkeeping

Excluded:

- ingest, bridge, Unreal, spotting, moisture, or overlay changes
- command or publication ordering changes
- altering the active-front work partition or CFL sampler

## Design Decisions And Rationale

- Attack the remaining reinit cost algorithmically instead of heuristically. Both the bounded-region and adaptive-cadence attempts already failed.
- Use a deterministic chamfer sweep so the approximation is stable for repeated runs.
- Keep interface seeding and sign assignment intact so the change is isolated to distance propagation rather than front classification rules.
- Add an explicit checkpoint commit item because this was a core solver-maintenance algorithm change.

## Implementation Details

- `src/engine.cpp`: the heap-based distance propagation inside `reinitializePhi()` was replaced with a deterministic chamfer sweep in the experiment and then reverted after the benchmark rejection
- existing tests already covered smoke and regression behavior; no extra test landed for this rejected slice
- `docs/2026-03-16_phase6_chamfer_phi_reinit_plan.md`: keep the rejection record and evidence
- `AGENTS.md`: record the rejection and the next hotspot gate

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`

## Current Status

- the CFL-sampling slice is committed at `ba64fee`
- this chamfer reinit slice was trialed, benchmarked twice, and then reverted after review
- the next hotspot follow-up should build on the already-landed CFL approximation rather than another reinit rewrite

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Replace the heap-based reinit propagation with a deterministic chamfer sweep in an experiment branch state
- [x] Run build, test, and benchmark validation
- [x] Record the observed `reinit_phi` timing and behavior impact in docs
- [ ] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status when the slice moves or is rejected
- update `MODEL_NOTES.md` only if the chamfer approximation lands
- update `docs/toolchain_and_determinism.md` only if the slice lands and changes the preferred hotspot baseline

## Risks Or Open Questions

- the chamfer approximation may change phi magnitudes enough to alter front classification and scenario summaries more than expected
- if a single forward/backward pass is too crude, the approximation may need an extra sweep pass to stabilize

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`
- repeated benchmark summaries from the experiment:
  - `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=7311.73 wall_ms_avg=7437.04 wall_ms_max=7562.35 digest=31d4d4945bd00bab`
  - `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=7463.70 wall_ms_avg=7468.34 wall_ms_max=7472.98 digest=31d4d4945bd00bab`
- repeated phase samples from the experiment:
  - `BENCHMARK_PHASES scenario=interactive_medium ... build_front_work_ms≈545-560 stable_dt_ms≈1350-1407 advance_front_ms≈2872-2985 reinit_phi_ms≈1917-1961`
  - `BENCHMARK_PHASES scenario=interactive_medium ... build_front_work_ms≈550-554 stable_dt_ms≈1376-1381 advance_front_ms≈2932-2949 reinit_phi_ms≈1951-1957`

## Outcome

- the chamfer sweep reduced `reinit_phi`, but the change still did not beat the `ba64fee` baseline in total wall-clock
- digest stability was preserved, so the rejection was performance-driven rather than correctness-driven
- the change was reverted instead of landed
