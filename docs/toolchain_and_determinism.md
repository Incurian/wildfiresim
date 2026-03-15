# Toolchain And Determinism Notes

## Toolchain

- Primary compiler family: MSVC via Visual Studio 2022
- Build system: CMake presets
- Managed commands: `scripts/configure.ps1`, `scripts/build.ps1`, `scripts/test.ps1`, `scripts/smoke_demo.ps1`, `scripts/benchmark.ps1`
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
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug
```

Use the managed entrypoints first. They are the canonical workflow for this repo now.

## Benchmark Snapshot

Observed locally on March 15, 2026 in this environment:

- `small_smoke`: about `1269.75 ms`, digest `e52444b0a946b6be`
- `interactive_medium`: about `12552.47 ms`, digest `76c2aa1227d8d647`
- `acreage_stress`: about `28757.31 ms`, digest `eb1bd95634ff4628`

These numbers are a baseline for future Phase 1+ comparisons, not a cross-machine performance guarantee.
