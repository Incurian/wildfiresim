# Phase 6 Phase Timing Instrumentation Plan

## Overview

We now have repeat summaries, but we still choose hotspots from total wall-clock alone. This slice adds opt-in phase timing instrumentation so benchmark runs can report where the time is going inside `advanceTo()` without changing the default runtime path.

## Scope

Included:

- add opt-in engine phase timing counters for the main `advanceTo()` subphases
- expose those counters to the benchmark tool
- add a benchmark flag and script plumbing to print phase timing lines on demand
- keep default runs and existing output unchanged unless phase timing is explicitly requested

Deferred:

- always-on timing in the engine
- GUI or file-based profile export
- cycle-level or per-function profiling

Excluded:

- changes to spread, spotting, moisture, or overlay behavior
- CI workflow changes
- Unreal, bridge, or ingest changes

## Design Decisions And Rationale

- Keep timing opt-in through the benchmark path so normal simulation runs do not pay the instrumentation overhead by default.
- Time the coarse phases that map to real optimization choices: command application, active-tile rebuild, active-front work build, dt selection, overlay decay, moisture update, front advance, spotting, phi reinit, and publish.
- Preserve existing benchmark output and add separate phase lines only when explicitly requested.
- Add a checkpoint/commit item because this slice changes the repo’s performance workflow.

## Implementation Details

- `include/wf/engine.hpp`, `src/engine.cpp`: add opt-in phase timing counters and an accessor
- `tools/wf_benchmark_main.cpp`: add a flag to print phase timing output
- `scripts/benchmark.ps1`: pass through the new phase timing flag
- `docs/2026-03-15_phase6_phase_timing_instrumentation_plan.md`: keep checklist and evidence current
- `AGENTS.md`, `README.md`, `docs/toolchain_and_determinism.md`: update if the slice lands

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`

## Current Status

- the benchmark repeat summary slice is committed at `b9df014`
- this phase timing instrumentation slice is implemented and validated locally
- the next step after recording this slice is to use the new phase data to choose between stable-dt/front-advance work and phi-reinit work

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Add opt-in engine phase timing counters and accessor
- [x] Add benchmark flag and script support for phase output
- [x] Run build, test, and benchmark validation
- [x] Record the observed phase breakdown in docs
- [ ] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status
- update `README.md` if benchmark usage changes materially
- update `docs/toolchain_and_determinism.md` if phase timing becomes part of the preferred performance workflow

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`
- observed output:
  - `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=11229.98 wall_ms_avg=11236.70 wall_ms_max=11243.41 digest=d47c2039e4d8e966`
  - `BENCHMARK_PHASES scenario=interactive_medium ... stable_dt_ms=3732.78..3736.50 advance_front_ms=3964.35..3987.10 reinit_phi_ms=2313.65..2316.11`

## Outcome

- benchmark runs can now emit opt-in per-phase timing lines without changing the default benchmark path
- the first measured breakdown shows the dominant `interactive_medium` buckets are `advance_front`, `computeStableDt`, and `reinitializePhi`
- the repo now has a concrete evidence path for choosing the next performance slice instead of inferring hotspots from total wall-clock alone
