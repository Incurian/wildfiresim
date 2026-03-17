# Phase 6 Lazy Overlay Decay Plan

## Overview

`decayOverlays()` still sweeps the entire grid every step even though suppression overlays usually cover a tiny fraction of the landscape. This slice replaces that whole-domain decay with sparse overlay-active bookkeeping so only treated cells are revisited.

The goal is to preserve overlay semantics and existing public surfaces while removing another obvious large-domain cost from the realtime loop.

## Scope

Included:

- replace whole-domain overlay decay with sparse iteration over cells that currently carry retardant, water, or barrier state
- mark treated cells as overlay-active when dozer, retardant, or water commands paint them
- prune cells from the sparse overlay set once all overlay effects have decayed away
- add deterministic overlay regression coverage for decay and persistence semantics
- benchmark the change

Deferred:

- timestamp-only lazy decay with on-read materialization
- tile-level overlay compression or alternate overlay storage layouts
- suppression-calibration work beyond preserving current semantics

Excluded:

- changes to spread equations
- changes to active-tile rebuild logic
- bridge, protocol, or Unreal changes

## Design Decisions And Rationale

- Keep the canonical `DynamicFields` overlay grids current in-place. That preserves existing validation digests, frame payloads, and external read semantics.
- Track a sparse set of overlay-active cells instead of adding timestamp math to every overlay read path.
- Use a single shared active-cell registry for retardant, water, and barriers so mixed treatments on the same cells do not duplicate work.
- Drop cells from the sparse registry once all three overlay values are effectively zero.
- Add an explicit checkpoint/commit item because this is another hot-loop performance slice.

## Implementation Details

- `include/wf/engine.hpp`, `src/engine.cpp`: add overlay-active bookkeeping, update suppression paint paths, and replace whole-grid decay with sparse decay
- `tests/test_engine_overlays.cpp` or a similar focused engine test: cover decay and persistence semantics for treated cells
- `docs/2026-03-15_phase6_lazy_overlay_decay_plan.md`: keep checklist and evidence current
- `docs/toolchain_and_determinism.md`, `AGENTS.md`, `README.md`, `CODEX_HANDOVER.md`: update after validation if the slice lands

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- add deterministic overlay regression coverage around water/retardant decay and persistent barriers
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`

## Current Status

- the incremental active-tile rebuild slice is committed at `7c1c0df`
- this lazy overlay decay slice is implemented and validated locally
- the next step after recording this slice is the spread-cost reduction follow-up

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Replace whole-grid overlay decay with sparse overlay-active iteration
- [x] Add deterministic overlay regression coverage
- [x] Run build, test, smoke-demo, and benchmark validation
- [x] Record measured impact and any digest changes in docs
- [x] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status
- update `docs/toolchain_and_determinism.md` with measured benchmark deltas
- update `README.md` and `CODEX_HANDOVER.md` if the overlay-maintenance guidance materially changes

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- benchmark snapshot:
  - `small_smoke`: about `1281.61 ms`, digest `6bfd2f076a01be50`
  - `interactive_medium`: about `12072.23 ms`, digest `d47c2039e4d8e966`
  - `acreage_stress`: about `29842.79 ms`, digest `5d4ea94371e44223`

## Outcome

- overlay decay now iterates only cells that currently carry decaying suppression state instead of sweeping the whole grid each step
- the new regression proves water and retardant decay correctly while a persistent barrier on the same treated cell remains intact
- benchmark digests stayed identical to the active-tile rebuild baseline while all three wall-clock measurements improved again in this local Debug run
