# Wildfire Simulation Engine

`wildfiresim` is a realtime wildfire spread engine built around a tiled raster landscape, active-band signed-distance front tracking, suppression overlays, and transport-agnostic frame export.

The current codebase is intentionally performance-first. It aims to improve realism where it materially helps interactive behavior on consumer hardware, while avoiding model paths that are structurally incompatible with realtime simulation over thousands of acres.

## Current Status

The repo now has a validated Phase 0 engineering harness on top of the existing engine and demo:

- managed Visual Studio 2022 / CMake workflow scripts
- CTest-backed repo-owned tests
- synthetic fixture builders for regression and benchmark coverage
- benchmark runner with named scenarios and state digests
- Windows CI for configure/build/test
- the original `wildfire_demo` smoke surface

The simulation model still uses an approximate FBFM40-compatible catalog and lightweight stochastic spotting. The next major fidelity step is replacing the fuel catalog with a verified standard source and building on the new harness.

## Build And Validate

Preferred workflow from PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug
```

Useful benchmark options:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -List
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium
```

The managed scripts locate Visual Studio's bundled `cmake.exe` and `ctest.exe`, so they do not require those tools to be on `PATH`.

## Project Layout

- `include/wf/*.hpp`: public engine API, data structures, and validation helpers
- `src/`: core spread kernel, fuel catalog, geometry, moisture/weather logic, and validation support code
- `examples/demo_main.cpp`: smoke/demo executable
- `tools/`: benchmark runner and reusable benchmark scenarios
- `tests/`: repo-owned test harness plus focused unit/integration tests
- `scripts/`: managed configure/build/test/smoke/benchmark entrypoints
- `docs/`: roadmap, planning SOP, toolchain notes, and focused phase plans
- `MODEL_NOTES.md`: modeling assumptions, simplifications, and upgrade priorities
- `CODEX_HANDOVER.md`: single-file architecture and source snapshot for continuity
- `AGENTS.md`: repo workflow contract and current handoff

## Performance Baseline

Observed locally on March 15, 2026:

- `small_smoke`: about `1.27 s`
- `interactive_medium`: about `12.55 s`
- `acreage_stress`: about `28.76 s`

See [`docs/toolchain_and_determinism.md`](docs/toolchain_and_determinism.md) for the fuller validation flow, compile defaults, and digest baselines.

## Unreal-Facing Interface

The engine is still transport-agnostic:

- `submit(CommandPayload)` is the inbound command path
- `attachRealtimeSink(...)` is the outbound push path
- `buildFrameDelta(...)` supports pull-style synchronization

A minimal Unreal demo client is planned later in the roadmap, but Unreal is not part of Phase 0.
