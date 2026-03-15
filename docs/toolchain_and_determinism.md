# Toolchain And Determinism Notes

## Toolchain

- Primary compiler family: MSVC via Visual Studio 2022
- Build system: CMake presets
- Managed commands: `scripts/configure.ps1`, `scripts/build.ps1`, `scripts/test.ps1`, `scripts/ingest_smoke.ps1`, `scripts/protocol_smoke.ps1`, `scripts/smoke_demo.ps1`, `scripts/benchmark.ps1`
- Language level: C++20

This repo is intentionally MSVC-first so the core simulation workflow stays aligned with the broader Unreal Engine 5.7 toolchain family planned for later bidirectional demo work.

Future Unreal-facing work in this workspace should stay aligned with:

- local Unreal engine root: `D:\UE571`
- Unreal workflow references from `D:\spaceswarm\docs\unreal_lessons_learned.md`
- Unreal toolchain and runtime notes from `D:\spaceswarm\ue_client\README.md`

## Compile Defaults

The Phase 0 bootstrap enables:

- `/W4`
- `/EHsc`
- `/permissive-`
- `/utf-8`
- `/Zc:__cplusplus`
- `/Zc:preprocessor`
- `/fp:precise`

Warnings are treated as errors by default through `WF_WARNINGS_AS_ERRORS`.

Do not enable fast-math-style options in the simulation codepath. The current reproducibility target assumes stable floating-point behavior for the same build, platform, input scenario, and command schedule.

## Runtime Conventions Locked Down In Phase 0

- the tiled raster plus active-band signed-distance architecture remains the realtime baseline
- repo-owned managed scripts locate Visual Studio's bundled `cmake.exe` and `ctest.exe` through `vswhere`
- synthetic fixtures are checked in for smoke, regression, and benchmark coverage
- deterministic state digests exist for fixture-based regression checks
- the benchmark surface is separate from the demo executable
- transport and future client layers still wrap the engine through `submit(...)`, `attachRealtimeSink(...)`, and `buildFrameDelta(...)`

## Validation Flow

From PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug
```

Use the managed entrypoints first. They are the canonical workflow for this repo now.

## Benchmark Snapshot

Phase 0 baseline, observed locally on March 15, 2026 in this environment:

- `small_smoke`: about `1269.75 ms`, digest `e52444b0a946b6be`
- `interactive_medium`: about `12552.47 ms`, digest `76c2aa1227d8d647`
- `acreage_stress`: about `28757.31 ms`, digest `eb1bd95634ff4628`

Phase 1 verified-catalog snapshot, observed locally on March 15, 2026 after the Scott/Burgan replacement:

- `small_smoke`: about `1359.56 ms`, digest `14688a2a8bdc2311`
- `interactive_medium`: about `13380.75 ms`, digest `184bc6ccc283ae3e`
- `acreage_stress`: about `32292.70 ms`, digest `ac7189d516a7e267`

Repeated `acreage_stress` samples with the same Phase 1 digest in this environment landed at roughly:

- `31201.30 ms`
- `32176.89 ms`
- `32292.70 ms`

Phase 2 ingest snapshot, observed locally on March 15, 2026 after landing the load-time Arc ASCII and weather CSV importer:

- `scripts\ingest_smoke.ps1 -Configuration Debug`: `INGEST_SMOKE ... sim_time_s=120 ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=3761b7090ced4dcf`
- `small_smoke`: about `1276.92 ms`, digest `14688a2a8bdc2311`
- `interactive_medium`: about `12738.61 ms`, digest `184bc6ccc283ae3e`
- `acreage_stress`: about `30733.62 ms`, digest `ac7189d516a7e267`

Interpretation:

- the verified catalog changes the simulation outcome, so digest changes are expected
- `small_smoke` and `interactive_medium` remain near the old baseline
- `acreage_stress` is still above the old Phase 0 wall-clock baseline because the verified inputs sustain a somewhat larger long-run active footprint in the current runtime
- treat that large-scenario delta as a reviewed Phase 1 residual, not as an unnoticed regression
- the new ingest surface is load-time only, and the synthetic benchmark digests remained identical to the Phase 1 baseline after Phase 2 landed
- the checked-in ingest smoke fixture now provides a repo-owned validation path for importer behavior without requiring external GIS tooling

Phase 3 protocol snapshot, observed locally on March 15, 2026 after landing the bridge runtime and reference client:

- `scripts\protocol_smoke.ps1 -Configuration Debug`: `BRIDGE_READY`, `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `PROTOCOL_CLIENT_SUCCESS`
- `small_smoke`: about `1365.34 ms`, digest `14688a2a8bdc2311`
- `interactive_medium`: about `12977.64 ms`, digest `184bc6ccc283ae3e`
- `acreage_stress`: about `31404.57 ms`, digest `ac7189d516a7e267`

Interpretation:

- the Phase 3 bridge is transport-only, and the synthetic benchmark digests remained identical to the validated Phase 2 baseline
- runtime wall-clock stayed in the same band as the earlier validated baseline
- the repo now has a managed end-to-end protocol smoke path that exercises handshake, attach, ping/pong, command ack, and latest-only frame delivery without Unreal in the loop

These numbers are a baseline for future phase comparisons, not a cross-machine performance guarantee.
