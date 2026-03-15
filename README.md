# Wildfire Simulation Engine

`wildfiresim` is a realtime wildfire spread engine built around a tiled raster landscape, active-band signed-distance front tracking, suppression overlays, and transport-agnostic frame export.

The codebase is intentionally performance-first. It aims to improve realism where it materially helps interactive behavior on consumer hardware, while avoiding model paths that are structurally incompatible with realtime simulation over thousands of acres.

## Current Status

The repo now has validated Phase 0, Phase 1, Phase 2, and Phase 3 foundations:

- managed Visual Studio 2022 / CMake workflow scripts
- CTest-backed repo-owned tests
- synthetic fixture builders for regression and benchmark coverage
- benchmark runner with named scenarios and state digests
- Windows CI for configure/build/test
- a checked-in Scott/Burgan source table with provenance notes and runtime/catalog consistency tests
- a bounded load-time ingest path for aligned Arc ASCII landscape layers and scalar weather CSV timelines
- checked-in ingest fixtures plus a dedicated ingest smoke executable/script
- a versioned JSON-line messaging protocol over TCP
- an authoritative bridge runtime plus a reference CLI client
- the original `wildfire_demo` smoke surface

The simulation still uses lightweight stochastic spotting and other bounded heuristics around the standard catalog, and the data layer is intentionally preprocessed-data-first rather than full GIS tooling. The next major systems step is Phase 4: the minimal Unreal demo client.

## Build And Validate

Preferred workflow from PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug
```

Useful benchmark options:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -List
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium
```

The managed scripts locate Visual Studio's bundled `cmake.exe` and `ctest.exe`, so they do not require those tools to be on `PATH`.

## Fuel Catalog Provenance

The canonical checked-in source table is:

- [`data/fuel/scott_burgan_40_verified.csv`](data/fuel/scott_burgan_40_verified.csv)

Provenance and field-mapping notes live at:

- [`docs/fuel_catalog_provenance.md`](docs/fuel_catalog_provenance.md)

The runtime does not parse the CSV at startup. `src/fuel.cpp` contains the compiled mirror used by the engine, and the test suite verifies that the source-backed runtime fields still match the checked-in dataset.

## Landscape And Weather Ingest

Phase 2 adds a reproducible ingest contract built around manifest-driven Arc ASCII rasters and a scalar weather CSV:

- public API: [`include/wf/ingest.hpp`](include/wf/ingest.hpp)
- implementation: [`src/ingest.cpp`](src/ingest.cpp)
- contract notes: [`docs/landscape_weather_ingest.md`](docs/landscape_weather_ingest.md)
- checked-in sample fixture: [`data/fixtures/ingest_sample/`](data/fixtures/ingest_sample)

The ingest layer is load-time only. It normalizes preprocessed rasters into engine-native `LandscapeStatic` grids and weather keyframes before the simulation loop starts. Raw GeoTIFF parsing, reprojection, and gridded operational weather products remain later-phase work.

## Messaging Bridge

Phase 3 adds the first repo-owned bidirectional protocol layer:

- protocol and message mapping: [`include/wf/protocol.hpp`](include/wf/protocol.hpp), [`src/protocol.cpp`](src/protocol.cpp)
- TCP runtime and bridge host: [`include/wf/net.hpp`](include/wf/net.hpp), [`include/wf/bridge.hpp`](include/wf/bridge.hpp), [`src/net.cpp`](src/net.cpp), [`src/bridge.cpp`](src/bridge.cpp)
- bridge executable: [`tools/wf_bridge_main.cpp`](tools/wf_bridge_main.cpp)
- reference client: [`tools/wf_protocol_client_main.cpp`](tools/wf_protocol_client_main.cpp)
- protocol notes: [`docs/messaging_protocol.md`](docs/messaging_protocol.md)

Protocol v1 uses newline-delimited JSON over TCP with explicit `hello`, `welcome`, `attach`, `ping`, `pong`, `submit_command`, `command_ack`, `protocol_error`, and `frame` flows. Frame delivery is latest-only per attached client so slow consumers do not stall the authoritative sim loop.

## Project Layout

- `include/wf/*.hpp`: public engine API, data structures, validation helpers, ingest interfaces, and messaging/bridge surfaces
- `src/`: core spread kernel, verified fuel catalog, ingest normalization, messaging/bridge runtime, geometry, moisture/weather logic, and validation support code
- `examples/demo_main.cpp`: smoke/demo executable
- `tools/`: benchmark runner, ingest smoke executable, bridge/runtime tools, and reusable benchmark scenarios
- `tests/`: repo-owned test harness plus focused unit/integration tests
- `scripts/`: managed configure/build/test/ingest-smoke/protocol-smoke/demo-smoke/benchmark entrypoints
- `data/fuel/`: checked-in canonical fuel source tables used for provenance and validation
- `data/fixtures/ingest_sample/`: checked-in sample ingest inputs for importer validation and smoke coverage
- `docs/`: roadmap, planning SOP, toolchain notes, provenance notes, and focused phase plans
- `MODEL_NOTES.md`: modeling assumptions, simplifications, and upgrade priorities
- `CODEX_HANDOVER.md`: single-file architecture and source snapshot for continuity
- `AGENTS.md`: repo workflow contract and current handoff

## Performance Snapshot

Observed locally on March 15, 2026 after the Phase 3 bridge landing:

- protocol smoke: `BRIDGE_READY`, `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `PROTOCOL_CLIENT_SUCCESS`
- `small_smoke`: about `1.37 s`, digest `14688a2a8bdc2311`
- `interactive_medium`: about `12.98 s`, digest `184bc6ccc283ae3e`
- `acreage_stress`: about `31.40 s`, digest `ac7189d516a7e267`

The synthetic benchmark digests are unchanged from the validated Phase 2 baseline, which is the expected outcome for a transport-only slice. See [`docs/toolchain_and_determinism.md`](docs/toolchain_and_determinism.md) for the fuller validation notes, the protocol smoke record, and the updated benchmark snapshot.

## Unreal-Facing Interface

The engine remains transport-agnostic at the core, but it now has a validated repo-owned bridge layer:

- `submit(CommandPayload)` is the inbound command path
- `buildFrameDelta(...)` plus `summary()` are the current outbound bridge path
- `buildFrameDelta(...)` supports pull-style synchronization

A minimal Unreal demo client is planned next, but Unreal is not part of Phase 3.
