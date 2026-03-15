# Phase 6 Chamfer Phi Reinit Plan

## Overview

The remaining `reinitializePhi()` cost is now large enough that another cadence or region-selection heuristic is less attractive than changing the rebuild algorithm itself. This slice replaces the priority-queue distance rebuild with a faster approximate chamfer-style sweep so phi maintenance becomes linear-time instead of heap-driven.

## Scope

Included:

- replace the priority-queue `reinitializePhi()` propagation with an approximate chamfer-style distance sweep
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
- Use a deterministic two-pass or multi-pass chamfer sweep so the approximation is stable for repeated runs.
- Keep interface seeding and sign assignment intact so the change is isolated to distance propagation rather than front classification rules.
- Add an explicit checkpoint commit item because this changes a core solver-maintenance algorithm.

## Implementation Details

- `src/engine.cpp`: replace the heap-based distance propagation inside `reinitializePhi()` with a deterministic chamfer sweep over the seeded interface cells
- `tests/`: add focused coverage only if the new reinit path needs a dedicated seam beyond the existing smoke and regression tests
- `docs/2026-03-16_phase6_chamfer_phi_reinit_plan.md`: keep checklist and evidence current
- `AGENTS.md`, `MODEL_NOTES.md`, `docs/toolchain_and_determinism.md`: record the landed slice and its approximation/performance impact if it earns a landing

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`

## Current Status

- the CFL-sampling slice is committed at `ba64fee`
- the adaptive phi reinit cadence and bounded-region reinit follow-ups were both rejected
- this chamfer reinit slice is now the leading follow-up candidate

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [ ] Replace the heap-based reinit propagation with a deterministic chamfer sweep
- [ ] Run build, test, and benchmark validation
- [ ] Record the observed `reinit_phi` timing and behavior impact in docs
- [ ] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status as the slice moves
- update `MODEL_NOTES.md` if the chamfer approximation lands
- update `docs/toolchain_and_determinism.md` if the slice lands and changes the preferred hotspot baseline

## Risks Or Open Questions

- the chamfer approximation may change phi magnitudes enough to alter front classification and scenario summaries more than expected
- if a single forward/backward pass is too crude, the approximation may need an extra sweep pass to stabilize
