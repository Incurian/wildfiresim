# Phase 6 Spread Cost Reduction Plan

## Overview

The hottest remaining core-engine duplication is the pre-step active-tile scan done once during the CFL pass and then again during the front advance. Because the current step order applies overlay decay and moisture catch-up between those two phases, a shared full-spread cache would change behavior. This slice instead builds a reusable active-front work list once per step so the engine only scans/filter active cells and computes `phi` gradients once before paying the two state-sensitive spread solves.

The goal is to reduce duplicate `computeSpread()` cost without changing the model surface or widening public API scope.

## Scope

Included:

- build a reusable active-front work list once per step in deterministic tile/cell order
- reuse that work list for both stable-dt selection and front advancement
- preserve the existing full spread solve for front advancement, spotting, and frame extraction
- keep the public engine API unchanged
- benchmark the change

Deferred:

- reuse of spread work for spotting and frame/front extraction
- algorithmic changes to the spread model itself
- new parallel spread-cache layouts or task systems

Excluded:

- changes to active-tile rebuild logic
- changes to overlay semantics
- bridge, protocol, or Unreal changes

## Design Decisions And Rationale

- Keep the current step ordering intact. `computeStableDt()` runs before overlay decay and moisture catch-up, while `advanceFront()` runs after both, so sharing one full-spread cache across them would silently change the model.
- Reuse only state that remains valid across that boundary: the active-cell membership, `phi0`, gradient magnitude, and front normal derived from `phi`.
- Preserve deterministic tile/cell traversal order so behavior stays stable when OpenMP is off.
- Add an explicit checkpoint/commit item because this is another core-loop performance slice.

## Implementation Details

- `include/wf/engine.hpp`, `src/engine.cpp`: add a step-local active-front work-item struct and replace the duplicated active-tile scanning hot path where safe
- `docs/2026-03-15_phase6_spread_cost_reduction_plan.md`: keep checklist and evidence current
- `docs/toolchain_and_determinism.md`, `AGENTS.md`, `README.md`, `CODEX_HANDOVER.md`: update after validation if the slice lands

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- rely on unchanged deterministic benchmark digests as the primary regression signal for this optimization

## Current Status

- the sparse overlay decay slice is committed at `e9f7e08`
- this spread-cost reduction slice is implemented and validated locally
- the next step after recording this slice is the next hotspot review, starting with spotting/event generation

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Build a reusable active-front work list once per step
- [x] Reuse the work list for both stable-dt selection and front advancement while preserving the existing full-spread call sites
- [x] Run build, test, smoke-demo, and benchmark validation
- [x] Record measured impact and any digest changes in docs
- [x] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status
- update `docs/toolchain_and_determinism.md` with measured benchmark deltas
- update `README.md` and `CODEX_HANDOVER.md` if the hot-path guidance materially changes

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- benchmark snapshot:
  - `small_smoke`: about `1230.43 ms`, digest `6bfd2f076a01be50`
  - `interactive_medium`: about `11376.53 ms`, digest `d47c2039e4d8e966`
  - `acreage_stress`: about `28323.07 ms`, digest `5d4ea94371e44223`

## Outcome

- the step now builds the active-front work list once and reuses it for both stable-dt selection and the later front advance
- benchmark digests stayed identical to the sparse overlay decay baseline, so the work-list reuse preserved current runtime behavior
- all three benchmark scenarios improved again in this local Debug run, with the largest gain still on `acreage_stress`
