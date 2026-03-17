# Phase 6 Moisture Bookkeeping Optimization Plan

## Overview

The active-moisture slice landed the right scheduling and locality behavior, but the Debug `acreage_stress` benchmark moved higher instead of lower. This follow-up slice targets the most obvious bookkeeping cost in that path: duplicate halo-cell collection and sort/unique work during active-region moisture updates.

The slice is intentionally narrow. It is a performance-hardening pass on the existing active-moisture design, not another model change.

## Scope

Included:

- replace duplicate cell accumulation plus sort/unique with tile-level deduplication before cell expansion
- keep the active-tile-plus-halo update footprint identical to the current slice
- preserve current digests and runtime behavior shape
- measure whether the large-scenario residual improves after the bookkeeping change

Deferred:

- broader moisture-model redesign
- sparse per-cell storage or compression
- larger active-region scheduling changes beyond tile-level bookkeeping
- release-build profiling and deeper algorithmic rework if this pass is insufficient

Excluded:

- changes to weather ingest
- changes to moisture equations or cadence semantics
- transport, Unreal, or protocol work

## Design Decisions And Rationale

- Optimize the selector first. The current path can push the same halo cells many times and then sort/unique them away; deduping halo tiles up front is a smaller, lower-risk change.
- Keep behavior identical. The selected cell set should not change, only how it is enumerated.
- Use benchmark evidence as the success gate. This slice exists because `acreage_stress` regressed after the last change.
- Add a checkpoint/commit item because the result may be "measured improvement" or "residual remains"; either way it should be recorded explicitly.

## Implementation Details

- `src/engine.cpp`: replace duplicate halo-cell accumulation with tile-level deduplication before cell enumeration
- `docs/2026-03-15_phase6_moisture_bookkeeping_optimization_plan.md`: keep checklist and evidence current
- `docs/toolchain_and_determinism.md`, `AGENTS.md`, `README.md`, `CODEX_HANDOVER.md`: update after validation if the slice lands

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- compare benchmark digests to the current baseline to confirm the optimization did not change behavior
- run `powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug` only if the engine change affects shared runtime seams enough to warrant a transport sanity pass

## Current Status

- the gridded weather ingest slice is complete locally and committed at `2c99d58`
- this moisture-bookkeeping optimization slice is complete locally
- validation is complete for build, test, and benchmark comparison

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Replace duplicate cell accumulation with tile-level deduplication
- [x] Run build, test, and benchmark validation
- [x] Record measured impact and digest stability in docs
- [x] Create a post-validation checkpoint commit for the completed slice

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- benchmark snapshot after the optimization:
  - `small_smoke`: `1338.37 ms`, digest `644a9a0066515208`
  - `interactive_medium`: `12959.87 ms`, digest `f9c0b736526503b2`
  - `acreage_stress`: `33185.29 ms`, digest `ad681fb4ebd0e7fb`
- comparison against the pre-optimization baseline:
  - digests remained identical across all three benchmark scenarios
  - `interactive_medium` improved by about `91.61 ms`
  - `acreage_stress` improved by about `740.85 ms`
  - `small_smoke` moved by about `4.00 ms`, which is noise-level relative to the larger-scenario gain

## Documentation Updates

- update `AGENTS.md` workstream and handoff status
- update `docs/toolchain_and_determinism.md` with the measured benchmark delta
- update `README.md` and `CODEX_HANDOVER.md` only if the observed performance guidance materially changes
