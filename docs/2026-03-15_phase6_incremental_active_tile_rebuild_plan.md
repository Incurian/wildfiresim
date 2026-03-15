# Phase 6 Incremental Active Tile Rebuild Plan

## Overview

`rebuildActiveTiles()` still rescans the full grid, which is one of the clearest remaining whole-domain costs in the realtime loop. This slice replaces that with a candidate-tile rebuild seeded from prior active tiles and explicit ignition/perimeter hints.

The goal is to preserve behavior while cutting the per-step work needed to maintain the active tile set.

## Scope

Included:

- replace whole-grid active-tile rebuild with a candidate-tile scan driven by prior active tiles plus bounded halo expansion
- mark new fire-state injections such as ignitions and perimeter initialization as active-tile rebuild hints
- keep a full-scan fallback only for startup/reset cases where no bounded candidate set exists yet
- add deterministic coverage proving delayed far-away ignitions still become active without the old whole-grid sweep
- benchmark the change

Deferred:

- event-driven or cell-delta-driven active tile maintenance
- active tile caching across reinitialization boundaries beyond bounded candidate reuse
- parallel active-tile rebuild work

Excluded:

- changes to spread equations
- changes to moisture or overlay semantics
- transport, bridge, or Unreal changes

## Design Decisions And Rationale

- Derive candidate tiles from the previous active set first. Most steps should only need a local rebuild.
- Expand candidates by a bounded tile halo based on the active band and the current maximum per-step travel budget.
- Track explicit ignition/perimeter hints so new remote fire islands are still discovered without a full scan.
- Keep a rare full-scan fallback for initialization/reset paths instead of pretending the candidate set always exists.
- Add a checkpoint/commit item because this is a core performance change in the hottest loop.

## Implementation Details

- `include/wf/engine.hpp`, `src/engine.cpp`: add candidate-tile rebuild helpers, ignition/perimeter dirty hints, and the bounded rebuild path
- `tests/test_engine_smoke.cpp` or a new focused engine test: add delayed remote-ignition coverage
- `docs/2026-03-15_phase6_incremental_active_tile_rebuild_plan.md`: keep checklist and evidence current
- `docs/toolchain_and_determinism.md`, `AGENTS.md`, `README.md`, `CODEX_HANDOVER.md`: update after validation if the slice lands

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- add deterministic engine coverage for remote ignition discovery under the new bounded rebuild path
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`

## Current Status

- the Phase 6 spotting-calibration scaffold slice is complete locally and committed at `aabf15b`
- this incremental active-tile rebuild slice is implemented and validated locally
- the next step after recording this slice is the lazy overlay decay follow-up

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Replace whole-grid rebuild with bounded candidate-tile scanning
- [x] Add deterministic remote-ignition regression coverage
- [x] Run build, test, smoke-demo, and benchmark validation
- [x] Record measured impact and any digest changes in docs
- [ ] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status
- update `docs/toolchain_and_determinism.md` with measured benchmark deltas
- update `README.md` and `CODEX_HANDOVER.md` if the active-tile maintenance guidance materially changes

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- benchmark snapshot:
  - `small_smoke`: about `1310.62 ms`, digest `6bfd2f076a01be50`
  - `interactive_medium`: about `12659.20 ms`, digest `d47c2039e4d8e966`
  - `acreage_stress`: about `31641.15 ms`, digest `5d4ea94371e44223`

## Outcome

- `rebuildActiveTiles()` now uses bounded candidate-tile scanning seeded from prior active tiles plus explicit ignition hints, with a full-scan fallback for startup/reset paths
- the new regression proves a delayed remote ignition still becomes active under the bounded rebuild path
- all three benchmark scenarios improved in this local Debug run even though the slice intentionally changed the benchmark digests
