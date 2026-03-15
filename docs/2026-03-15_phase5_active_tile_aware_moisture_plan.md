# Phase 5 Active-Tile-Aware Moisture Plan

## Overview

This slice reduces one of the remaining whole-domain costs in the core engine: moisture updates still sweep every cell on each moisture cadence tick, even when fire activity is localized. The goal is to move moisture maintenance toward the active simulation footprint without corrupting state when a previously inactive region becomes relevant later.

The slice stays performance-first. It does not replace the existing moisture model. It changes where and when that model is applied by introducing per-cell catch-up semantics and an active-region update set derived from the engine's existing active-tile surface.

## Scope

Included:

- add per-cell moisture last-update tracking so inactive regions can be caught up when they become relevant
- update moisture on an active-tile-derived subset plus a small halo instead of sweeping the whole domain every cadence tick
- keep a deterministic full-grid fallback when no active region exists yet
- add focused regression coverage proving subset catch-up matches repeated full-grid cadence for the updated cells
- measure benchmark impact after the change and keep bridge/Unreal smoke surfaces green

Deferred:

- replacing the existing timelag moisture model
- weather ingest changes or gridded weather fields
- fuel-specific retuning beyond what is needed to preserve the current behavior shape
- sparse storage or compression for moisture fields

Excluded:

- Nelson-class moisture physics
- any change that makes moisture state depend on nondeterministic traversal or thread scheduling
- large public API redesign of the weather layer

## Design Decisions And Rationale

- Preserve the current moisture equations. The slice is about update locality and bookkeeping, not model replacement.
- Track a per-cell last-update time so previously inactive regions can be caught up when they enter the active region later.
- Catch up using the existing cadence step size rather than one large collapsed step. That keeps the subset path closer to the current whole-grid behavior across changing weather.
- Derive the update set from active tiles plus a small halo. That gives nearby soon-to-burn cells fresher moisture without expanding back to a whole-domain sweep.
- Keep a full-grid fallback when no active tiles exist. Startup and quiet periods should stay simple and correct.
- Add checkpoint/commit items because this slice changes core update scheduling and benchmark behavior.

## Implementation Details

- `include/wf/weather.hpp`, `src/weather.cpp`: add subset/catch-up moisture update helpers while preserving the current full-grid path where useful
- `include/wf/engine.hpp`, `src/engine.cpp`: add moisture last-update storage, active-region index selection, and cadence scheduling updates
- `tests/test_weather.cpp`: add deterministic subset catch-up coverage
- `tests/test_engine_smoke.cpp` or a new focused engine test only if the engine scheduling path needs direct coverage beyond the weather-level regression
- `docs/2026-03-15_phase5_active_tile_aware_moisture_plan.md`: keep checklist and evidence current
- `docs/toolchain_and_determinism.md`, `AGENTS.md`, `CODEX_HANDOVER.md`, `MODEL_NOTES.md`: update after validation if the slice lands

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- add deterministic tests proving subset catch-up matches repeated full-grid cadence for the same cells and timestamps
- `powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`

## Current Status

- the previous Phase 5 terrain wind correction slice is complete locally
- this moisture slice is complete locally
- validation is complete across core, protocol, Unreal, benchmark, and demo surfaces

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Add per-cell moisture last-update tracking and active-region subset selection
- [x] Add deterministic subset catch-up regression coverage
- [x] Run core, protocol, Unreal smoke, and benchmark validation
- [x] Record runtime impact and behavior notes in docs
- [x] Create a post-validation checkpoint commit for the completed slice

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\build_unreal_client.ps1 -ClientConfiguration Development`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug`
- protocol smoke markers remained green: `BRIDGE_READY`, `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `PROTOCOL_CLIENT_SUCCESS`
- Unreal smoke markers remained green: `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `Wildfire connected`, `Wildfire render update`, `Wildfire command ack`, `Wildfire smoke success`
- benchmark snapshot after the slice:
  - `small_smoke`: `1334.37 ms`, digest `644a9a0066515208`
  - `interactive_medium`: `13051.48 ms`, digest `f9c0b736526503b2`
  - `acreage_stress`: `33926.14 ms`, digest `ad681fb4ebd0e7fb`
- demo smoke summary after the slice:
  - `sim_time_s=720`
  - `active_tiles=21`
  - `burning_cells=11347`
  - `burned_cells=2857`
  - `burned_area_acres=1403.95`
  - `queued_commands=107`
- observed runtime note: `small_smoke` and `interactive_medium` stayed close to the previous terrain-slice wall-clock band, while `acreage_stress` moved higher in this Debug build; treat that large-scenario delta as a reviewed residual for later performance-focused follow-up, not an undocumented improvement claim

## Documentation Updates

- update `AGENTS.md` workstream and handoff status
- update `MODEL_NOTES.md` if the moisture runtime notes need refinement
- update `CODEX_HANDOVER.md` summary sections and next gate
- update `docs/toolchain_and_determinism.md` with observed runtime impact
