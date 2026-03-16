# Wildfire Simulation Engine

`wildfiresim` is a realtime wildfire spread engine built around a tiled raster landscape, active-band signed-distance front tracking, suppression overlays, and transport-agnostic frame export.

The codebase is intentionally performance-first. It aims to improve realism where it materially helps interactive behavior on consumer hardware, while avoiding model paths that are structurally incompatible with realtime simulation over thousands of acres.

## Current Status

The repo now has validated Phase 0, Phase 1, Phase 2, Phase 3, and Phase 4 foundations:

- managed Visual Studio 2022 / CMake workflow scripts
- CTest-backed repo-owned tests
- synthetic fixture builders for regression and benchmark coverage
- benchmark runner with named scenarios and state digests
- Windows CI for configure/build/test
- a checked-in Scott/Burgan source table with provenance notes and runtime/catalog consistency tests
- a bounded load-time ingest path for aligned Arc ASCII landscape layers and scalar weather CSV timelines
- gridded weather ingest for preprocessed Arc ASCII keyframes via a repo-owned weather manifest
- an offline vegetation-scenario package builder that maps source vegetation classes into runtime fuel IDs and emits a standard landscape manifest package
- checked-in ingest fixtures plus dedicated ingest smoke and landscape-prep executables/scripts
- a versioned JSON-line messaging protocol over TCP
- an authoritative bridge runtime plus a reference CLI client
- a repo-owned Unreal 5.7 demo client with managed editor-build and headless smoke workflows
- a bounded terrain-aware wind exposure / lee-shelter correction in the core spread path
- active-tile-aware moisture cadence updates with per-cell catch-up and full-grid fallback
- incremental active-tile rebuilds driven by prior active tiles plus explicit ignition hints
- sparse suppression-overlay decay over treated cells instead of whole-domain overlay sweeps
- reusable active-front work lists across CFL selection and front advancement
- the original `wildfire_demo` smoke surface

The simulation still uses lightweight stochastic spotting and other bounded heuristics around the standard catalog, and the data layer is intentionally preprocessed-data-first rather than full GIS tooling. The roadmap now prioritizes remaining data, integration, performance, and planning surfaces ahead of further fire-physics work. The newest landed data slice adds vegetation-scenario packaging from aligned Arc ASCII source rasters via an explicit mapping CSV.

## Build And Validate

Preferred workflow from PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\build_unreal_client.ps1 -ClientConfiguration Development
powershell -ExecutionPolicy Bypass -File scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development
```

Useful benchmark options:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -List
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 3
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases
```

The managed core scripts locate Visual Studio's bundled `cmake.exe` and `ctest.exe`, so they do not require those tools to be on `PATH`. The Unreal workflow assumes the aligned local engine root at `D:\UE571`. Repeated benchmark runs now emit a `BENCHMARK_SUMMARY` line and fail if identical repeats disagree on digest, and `-Phases` adds opt-in `BENCHMARK_PHASES` output for hotspot review.

## Fuel Catalog Provenance

The canonical checked-in source table is:

- [`data/fuel/scott_burgan_40_verified.csv`](data/fuel/scott_burgan_40_verified.csv)

Provenance and field-mapping notes live at:

- [`docs/fuel_catalog_provenance.md`](docs/fuel_catalog_provenance.md)

The runtime does not parse the CSV at startup. `src/fuel.cpp` contains the compiled mirror used by the engine, and the test suite verifies that the source-backed runtime fields still match the checked-in dataset.

## Landscape And Weather Ingest

Phase 2 adds a reproducible ingest contract built around manifest-driven Arc ASCII rasters and a scalar weather CSV, plus a follow-on offline builder for vegetation-class-driven landscape packaging:

- runtime ingest API: [`include/wf/ingest.hpp`](include/wf/ingest.hpp)
- runtime ingest implementation: [`src/ingest.cpp`](src/ingest.cpp)
- scenario-prep API: [`include/wf/scenario_prep.hpp`](include/wf/scenario_prep.hpp)
- scenario-prep implementation: [`src/scenario_prep.cpp`](src/scenario_prep.cpp)
- managed builder script: [`scripts/prepare_landscape.ps1`](scripts/prepare_landscape.ps1)
- contract notes: [`docs/landscape_weather_ingest.md`](docs/landscape_weather_ingest.md)
- checked-in sample fixture: [`data/fixtures/ingest_sample/`](data/fixtures/ingest_sample)

The runtime ingest layer is load-time only. It normalizes preprocessed rasters into engine-native `LandscapeStatic` grids and weather keyframes before the simulation loop starts. The new builder takes an aligned vegetation-class raster plus an explicit mapping CSV and emits a standard runtime landscape package. Weather input can now arrive either as the original scalar CSV or as a gridded Arc ASCII weather manifest. Raw GeoTIFF parsing, reprojection, and operational weather-product download tooling still remain later-phase work.

## Messaging Bridge

Phase 3 adds the first repo-owned bidirectional protocol layer:

- protocol and message mapping: [`include/wf/protocol.hpp`](include/wf/protocol.hpp), [`src/protocol.cpp`](src/protocol.cpp)
- TCP runtime and bridge host: [`include/wf/net.hpp`](include/wf/net.hpp), [`include/wf/bridge.hpp`](include/wf/bridge.hpp), [`src/net.cpp`](src/net.cpp), [`src/bridge.cpp`](src/bridge.cpp)
- bridge executable: [`tools/wf_bridge_main.cpp`](tools/wf_bridge_main.cpp)
- reference client: [`tools/wf_protocol_client_main.cpp`](tools/wf_protocol_client_main.cpp)
- protocol notes: [`docs/messaging_protocol.md`](docs/messaging_protocol.md)

Protocol v1 uses newline-delimited JSON over TCP with explicit `hello`, `welcome`, `attach`, `ping`, `pong`, `submit_command`, `command_ack`, `protocol_error`, and `frame` flows. Frame delivery is latest-only per attached client so slow consumers do not stall the authoritative sim loop.

## Unreal Client

Phase 4 adds the first repo-owned Unreal demo client:

- project root: [`ue_client/`](ue_client)
- workflow notes: [`docs/unreal_client.md`](docs/unreal_client.md)
- client quickstart: [`ue_client/README.md`](ue_client/README.md)
- managed build script: [`scripts/build_unreal_client.ps1`](scripts/build_unreal_client.ps1)
- managed smoke script: [`scripts/smoke_unreal_client.ps1`](scripts/smoke_unreal_client.ps1)

The validated Phase 4 surface is the editor target plus the headless smoke loop. `scripts\build_unreal_client.ps1` builds the editor target by default, and `scripts\smoke_unreal_client.ps1` proves bridge connect, frame consumption, render update, command acknowledgement, and clean self-exit. Optional standalone game-target builds remain deferred because they are not needed for the minimal demo loop and have shown an Unreal/toolchain-side compiler failure in this local environment.

## Project Layout

- `include/wf/*.hpp`: public engine API, data structures, validation helpers, ingest interfaces, and messaging/bridge surfaces
- `src/`: core spread kernel, verified fuel catalog, ingest normalization, messaging/bridge runtime, geometry, moisture/weather logic, and validation support code
- `examples/demo_main.cpp`: smoke/demo executable
- `tools/`: benchmark runner, ingest smoke executable, landscape package builder, bridge/runtime tools, and reusable benchmark scenarios
- `tests/`: repo-owned test harness plus focused unit/integration tests
- `scripts/`: managed configure/build/test/prepare-landscape/ingest-smoke/protocol-smoke/demo-smoke/benchmark/Unreal entrypoints
- `data/fuel/`: checked-in canonical fuel source tables used for provenance and validation
- `data/fixtures/ingest_sample/`: checked-in sample ingest inputs for importer validation and smoke coverage
- `docs/`: roadmap, planning SOP, toolchain notes, provenance notes, Unreal workflow notes, and focused phase plans
- `ue_client/`: Unreal project, runtime module, and repo-owned demo client code
- `MODEL_NOTES.md`: modeling assumptions, simplifications, and upgrade priorities
- `CODEX_HANDOVER.md`: single-file architecture and source snapshot for continuity
- `AGENTS.md`: repo workflow contract and current handoff

## Performance Snapshot

Observed locally on March 15, 2026 after the Phase 6 spread-cost reduction slice:

- protocol smoke: `BRIDGE_READY`, `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `PROTOCOL_CLIENT_SUCCESS`
- Unreal smoke: `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `Wildfire connected`, `Wildfire render update`, `Wildfire command ack`, `Wildfire smoke success`
- `small_smoke`: about `1.23 s`, digest `6bfd2f076a01be50`
- `interactive_medium`: about `11.38 s`, digest `d47c2039e4d8e966`
- `acreage_stress`: about `28.32 s`, digest `5d4ea94371e44223`

This slice reuses a prefiltered active-front work list across the CFL scan and the later front advance. The benchmark digests stayed fixed relative to the sparse overlay decay baseline, and wall-clock improved again across all three named scenarios in this local Debug run. See [`docs/toolchain_and_determinism.md`](docs/toolchain_and_determinism.md) for the fuller validation notes.

## Integration Surface

The engine remains transport-agnostic at the core, and the validated downstream surfaces are now:

- `submit(CommandPayload)` for inbound interventions
- `buildFrameDelta(...)` plus `summary()` for outbound synchronization
- the Phase 3 JSON-line bridge runtime for network transport
- the Phase 4 Unreal client for thin visualization and operator messaging

