# Phase 6 CFL Sampling Plan

## Overview

After the front-work partition slice, `computeStableDt()` remains one of the largest measured buckets. This slice targets that cost directly with deterministic sampling plus a conservative safety inflation, so the runtime does not scan every spread-work cell just to estimate the CFL limit.

## Scope

Included:

- add deterministic sampling to `computeStableDt()` for spread-work cells
- apply a conservative ROS inflation factor so the sampled estimate stays on the safe side
- keep the full spread solve in `advanceFront()` unchanged
- re-measure `stable_dt` and overall runtime on the `070347d` baseline

Deferred:

- per-tile or cross-step ROS caches
- more changes to `advanceFront()` or `reinitializePhi()`
- exact digest preservation

Excluded:

- ingest, bridge, Unreal, spotting, moisture, or overlay changes
- changes to command ordering or publication timing
- changes to the spread model itself

## Design Decisions And Rationale

- Target the cost center directly. The adaptive-reinit follow-up showed that shaving a secondary bucket is not enough if `computeStableDt()` still dominates.
- Keep the approximation deterministic. Sampling order and stride should be stable for the same input so repeated runs remain reproducible.
- Apply a conservative safety inflation to the sampled ROS estimate so the chosen `dt` remains safely below the likely full-scan maximum.
- Add an explicit checkpoint commit item because this changes timestep selection behavior.

## Implementation Details

- `include/wf/engine.hpp`, `src/engine.cpp`: add the sampling/inflation rule inside `computeStableDt()`, likely with config surfaces or well-documented constants for stride and safety factor
- `tests/`: add focused coverage only if the new CFL path needs a deterministic seam beyond the existing smoke/front-work coverage
- `docs/2026-03-15_phase6_cfl_sampling_plan.md`: keep checklist and evidence current
- `AGENTS.md`, `MODEL_NOTES.md`, `docs/toolchain_and_determinism.md`: record the landed slice and its approximation/performance impact if it earns a landing

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`

## Current Status

- the front-work partition slice is committed at `070347d`
- the adaptive phi reinit cadence follow-up was rejected after benchmark review
- this CFL-sampling slice is implemented and validated locally

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Add deterministic CFL sampling with conservative ROS inflation
- [x] Run build, test, and benchmark validation
- [x] Record the observed `stable_dt` timing and behavior impact in docs
- [x] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status as the slice moves
- update `MODEL_NOTES.md` only if the CFL approximation lands
- update `docs/toolchain_and_determinism.md` if the slice lands and changes the preferred hotspot baseline

## Risks Or Open Questions

- if the safety inflation is too small, the timestep could become too optimistic and destabilize the front
- if the safety inflation is too large, the slice may save compute work but give back the win through smaller timesteps

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- observed benchmark summaries:
  - repeated `interactive_medium`: `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=7394.95 wall_ms_avg=7402.20 wall_ms_max=7409.45 digest=31d4d4945bd00bab`
  - `small_smoke`: about `935.99 ms`, digest `b1ec98127907602b`
  - `interactive_medium`: about `7367.59 ms`, digest `31d4d4945bd00bab`
  - `acreage_stress`: about `22141.99 ms`, digest `0026c27f303a717f`
- observed repeated `interactive_medium` phase sample:
  - `build_front_work_ms≈534-535`
  - `stable_dt_ms≈1324-1328`
  - `advance_front_ms≈2822-2838`
  - `reinit_phi_ms≈2093-2095`

## Outcome

- the slice earned a clear performance win: repeated `interactive_medium` dropped from the front-work-partition baseline average of about `8729.49 ms` to about `7402.20 ms`
- the deterministic CFL approximation intentionally changes runtime behavior, so digest and scenario-summary changes are expected and documented
- the smoke demo, full test suite, and full benchmark set all completed successfully after the change
