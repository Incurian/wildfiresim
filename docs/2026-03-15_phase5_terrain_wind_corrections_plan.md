# Phase 5 Terrain Wind Corrections Plan

## Overview

This slice is the first bounded Phase 5 fidelity upgrade. It adds terrain-aware wind exposure corrections that fit the existing realtime architecture and current imported terrain data. The target is not full microscale flow modeling. The target is a cheap local modifier that improves spread direction and rate in terrain-exposed versus lee-sheltered cells without breaking the consumer-hardware interaction budget.

## Scope

Included:

- add a lightweight terrain wind exposure modifier built from existing slope vectors and incident wind direction
- apply the correction inside the existing spread calculation before wind-driven spread terms are derived
- keep the implementation local, deterministic, and O(cells touched) with no new global solvers
- add focused regression coverage for exposed, neutral, and lee-sheltered terrain cases
- validate that the Phase 4 bridge and Unreal smoke surfaces remain green after the model change
- record observed runtime impact against the existing benchmark baseline

Deferred:

- historical spotting calibration against external incident datasets
- gridded wind-field ingest or mesoscale preprocessing
- channel-network or canyon-scale flow models that require wider-neighborhood solves
- moisture or suppression retuning beyond what is needed to keep the new correction bounded

Excluded:

- CFD, plume coupling, or atmospheric feedback
- iterative terrain wind solvers or multi-pass pressure approximations
- any change that turns terrain correction into a separate authoritative simulation layer

## Design Decisions And Rationale

- Use the existing `slope_x` / `slope_y` landscape inputs. They are already present in the core engine and importer, so Phase 5 can improve behavior without widening the ingest contract first.
- Keep the correction multiplicative and bounded. Terrain should modulate local wind effectiveness, not replace the current Rothermel-style vectoring path.
- Prefer direction-relative exposure over neighborhood-heavy terrain analysis. A dot-product style upslope/downslope exposure factor is cheap, deterministic, and appropriate for the realtime budget.
- Apply the correction before the effective wind term is capped and converted into `phi_w`, so the model still flows through the existing spread calculation and crown/spotting logic.
- Hold the correction to conservative caps so terrain improves realism without producing pathological acceleration on steep slopes.
- Add explicit checkpoint commits because this slice changes core spread behavior and will need validation/doc refresh together.

## Implementation Details

- `src/engine.cpp`: add the terrain wind exposure/shelter helper and integrate it into the local spread calculation
- `include/wf/engine.hpp`: only if a new config knob is required for bounded tuning
- `tests/test_engine_terrain.cpp`: add deterministic fixtures for exposure/shelter behavior
- `tests/support/wf_fixture_builders.*`: extend fixture helpers only if the new tests need reusable terrain setups
- `MODEL_NOTES.md`: refresh the modeled-feature description and next-upgrade list
- `docs/toolchain_and_determinism.md`: record runtime impact after validation
- `docs/2026-03-15_phase5_terrain_wind_corrections_plan.md`: keep the slice evidence and checklist current
- `AGENTS.md`, `CODEX_HANDOVER.md`, `README.md`: refresh status and next gate after validation

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- add deterministic terrain-wind regression coverage proving exposed terrain increases effective wind influence while lee-sheltered terrain reduces it within bounded caps
- `powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`

## Current Status

- Phase 5 terrain wind correction implementation is complete locally
- the correction is bounded, config-gated, and integrated into the existing spread path rather than introducing a separate terrain solver
- deterministic regression coverage, protocol smoke, Unreal smoke, and benchmark validation are complete

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- benchmark snapshot:
  - `small_smoke`: `1327.17 ms`, digest `700cad20b5fb37c4`
  - `interactive_medium`: `12969.56 ms`, digest `d651a8c404d14c8d`
  - `acreage_stress`: `31757.15 ms`, digest `b84a1b5a219f1bac`
- smoke markers:
  - protocol: `BRIDGE_READY`, `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `PROTOCOL_CLIENT_SUCCESS`
  - Unreal: `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `Wildfire connected`, `Wildfire render update`, `Wildfire command ack`, `Wildfire smoke success`

## Implementation Checklist

- [x] Create the focused Phase 5 plan and record it in `AGENTS.md`
- [x] Checkpoint the completed Phase 4 slice in git
- [x] Add the bounded terrain wind exposure/shelter correction in the core spread path
- [x] Add deterministic regression coverage for exposed and lee-sheltered cases
- [x] Run core, protocol, Unreal smoke, and benchmark validation
- [x] Record runtime impact and behavior notes in docs
- [x] Create a post-validation checkpoint commit for the completed Phase 5 slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status
- update `README.md` if the modeled-feature summary changes materially
- update `MODEL_NOTES.md` with the new terrain correction and remaining caveats
- update `CODEX_HANDOVER.md` summary sections and next gate
- update `docs/toolchain_and_determinism.md` with observed runtime impact
