# Phase 6 Spotting Candidate Scan Optimization Plan

## Overview

`generateSpottingEvents()` still rescans every cell in every active tile even though the preceding step already built a narrower active-front work list. This slice reuses that work list as the spotting candidate set so the event path stops paying for a second full active-tile scan.

The goal is to preserve current spotting behavior while cutting candidate discovery cost inside the main sim loop.

## Scope

Included:

- reuse the current step's active-front work list as the spotting candidate set
- preserve the existing spotting math, stochastic thresholds, and command outputs
- keep candidate iteration deterministic in tile/cell order
- benchmark the change

Deferred:

- caching or approximating the current-step spotting spread solve itself
- extract-front/sample optimizations outside the spotting path
- spotting model recalibration

Excluded:

- changes to spotting coefficients or probabilities
- changes to active-tile rebuild logic
- bridge, protocol, or Unreal changes

## Design Decisions And Rationale

- Reuse only the candidate list, not the spread results. Spotting runs after the front update at the new simulation time, so the current `computeSpread()` call must still happen on demand.
- Keep the previous deterministic tile/cell order by feeding spotting the already ordered active-front work list.
- Preserve the existing edge test and spotting event math exactly so unchanged benchmark digests remain the primary regression signal.
- Add an explicit checkpoint/commit item because this is another sim-loop performance slice.

## Implementation Details

- `include/wf/engine.hpp`, `src/engine.cpp`: change spotting-event generation to consume the current step's active-front work list instead of rescanning active tiles
- `docs/2026-03-15_phase6_spotting_candidate_scan_optimization_plan.md`: keep checklist and evidence current
- `docs/toolchain_and_determinism.md`, `AGENTS.md`, `README.md`, `CODEX_HANDOVER.md`: update after validation if the slice lands

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- rely on unchanged deterministic benchmark digests as the primary regression signal for this optimization

## Current Status

- the active-front work-list slice is committed at `a8145f5`
- this spotting candidate scan slice was evaluated locally and rejected
- candidate scanning over the active-front work list preserved digests but regressed `interactive_medium`, so it did not earn a landing

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Reuse the active-front work list as the spotting candidate set
- [x] Run build, test, and benchmark validation
- [x] Record measured impact and any digest changes in docs
- [ ] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status
- update `docs/toolchain_and_determinism.md` with measured benchmark deltas
- update `README.md` and `CODEX_HANDOVER.md` if the spotting hot-path guidance materially changes

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 3`
- benchmark snapshot from the attempted optimization:
  - `small_smoke`: about `1217.14 ms`, digest `6bfd2f076a01be50`
  - `interactive_medium`: about `11647.09 ms`, digest `d47c2039e4d8e966`
  - `acreage_stress`: about `28285.36 ms`, digest `5d4ea94371e44223`
- repeated `interactive_medium` samples:
  - `11818.74 ms`
  - `11701.42 ms`
  - `11774.96 ms`

## Outcome

- the candidate-scan change preserved benchmark digests, so it did not alter spotting behavior
- the measured runtime tradeoff was not good enough to keep: `small_smoke` and `acreage_stress` moved slightly down, but `interactive_medium` moved consistently up versus the `a8145f5` baseline
- this slice remains documented as a rejected experiment rather than a landed optimization
