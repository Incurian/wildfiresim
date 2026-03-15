# Phase 6 Spotting Calibration Scaffold Plan

## Overview

The current spotting model is intentionally lightweight, but its key probabilities and distance heuristics still live as embedded constants inside `engine.cpp`. This slice turns that into an explicit calibration scaffold without changing the model family: extract the spotting math into named config-driven helpers, keep the default behavior shape the same, and add deterministic tests around the resulting bounded functions.

This is preparation work for later case-study calibration. It does not attempt to fit the model to historical incidents yet.

## Scope

Included:

- move spotting probability and distance coefficients out of anonymous inline constants and into explicit config-backed surfaces
- factor the current spotting calculations into pure helper functions with deterministic unit coverage
- preserve current default runtime behavior as closely as possible
- benchmark after the refactor to confirm there is no meaningful performance regression

Deferred:

- tuning those parameters against historical incidents
- replacing the event-based spotting family with heavier ember transport physics
- spatially varying spotting parameters by fuel or weather product source beyond the current runtime inputs

Excluded:

- new external datasets
- protocol, bridge, or Unreal changes
- any change that makes spotting nondeterministic beyond the current seeded event model

## Design Decisions And Rationale

- Keep the model family. This slice is about making the existing heuristics legible and tuneable, not inventing a new spotting solver.
- Use pure helper functions for the calibration seams. Later data-fitting or regression work should be able to test those functions directly.
- Preserve the default coefficients so benchmark digests should stay stable or only move negligibly.
- Add a checkpoint/commit item because this slice changes runtime config surfaces and regression expectations.

## Implementation Details

- `include/wf/engine.hpp`, `src/engine.cpp`: add explicit spotting parameter fields and replace inline constants with named helper functions
- `tests/test_engine_spotting.cpp` or an equivalent focused test file: add deterministic coverage for event probability, mean distance, and ignition-probability bounds/monotonicity
- `docs/2026-03-15_phase6_spotting_calibration_scaffold_plan.md`: keep checklist and evidence current
- `MODEL_NOTES.md`, `AGENTS.md`, `CODEX_HANDOVER.md`, `docs/toolchain_and_determinism.md`: update after validation if the slice lands

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- compare digests to the current baseline to confirm the scaffold preserved default behavior

## Current Status

- the Phase 6 moisture-bookkeeping optimization slice is complete locally and committed at `05ee31f`
- this spotting-calibration scaffold slice is complete locally
- validation is complete for build, tests, and benchmark stability

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Extract spotting math into config-driven helper functions
- [x] Add deterministic spotting-helper regression coverage
- [x] Run build, test, and benchmark validation
- [x] Record digest stability and calibration-surface notes in docs
- [x] Create a post-validation checkpoint commit for the completed slice

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- deterministic coverage now verifies:
  - spotting event probability remains bounded and increases with hotter, windier, or crown-assisted conditions
  - spotting mean distance and directional spread sigma stay inside their configured limits
  - spotting ignition probability drops with wetter fuels or stronger wetness penalties
- benchmark snapshot after the scaffold:
  - `small_smoke`: `1332.04 ms`, digest `644a9a0066515208`
  - `interactive_medium`: `13071.29 ms`, digest `f9c0b736526503b2`
  - `acreage_stress`: `33263.02 ms`, digest `ad681fb4ebd0e7fb`
- digest note:
  - all three benchmark digests remained identical to the prior moisture-bookkeeping baseline, which is the main success criterion for this refactor

## Documentation Updates

- update `AGENTS.md` workstream and handoff status
- update `MODEL_NOTES.md` to note that spotting coefficients are now explicit calibration surfaces
- update `CODEX_HANDOVER.md` summary sections and next gate
- update `docs/toolchain_and_determinism.md` with the observed benchmark stability
