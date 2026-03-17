# First-Time Setup Guide

## Overview

This guide is the recommended onboarding path for a developer bringing up `wildfiresim` on a fresh machine.

It is intentionally practical. The goal is not to explain every subsystem up front. The goal is to get you from "fresh checkout" to a known-good end-to-end validation chain using the repo's managed scripts and checked-in fixtures.

By the end of this guide you should have verified:

- Visual Studio tool discovery works
- the core C++ targets build
- the repo-owned CTest suite passes
- the offline landscape package builder works
- the runtime ingest smoke path reproduces the checked-in digest
- the bridge and protocol smoke path works
- the standalone demo executable runs to completion

Optional follow-on sections then cover:

- Python GIS-backed preprocessing
- the Unreal demo client

## Recommended Execution Model

- `Windows PowerShell` is the recommended first-run surface.
- `WSL` is a validated editing surface, but the canonical build and validation path there still goes through the Windows PowerShell scripts.
- Run `build.ps1` and `test.ps1` sequentially against the same output tree. Do not run them in parallel.

If you are in WSL, keep editing in WSL but invoke the same scripts through:

```bash
WIN_PWSH="<path-to-windows-pwsh-exe>"
"$WIN_PWSH" -NoLogo -NoProfile -ExecutionPolicy Bypass -File scripts/configure.ps1
```

Use that same prefix for the other script calls shown below. If `pwsh.exe` is already available on your WSL `PATH`, you can point `WIN_PWSH` at that command name instead of an absolute path.

## Prerequisites

Minimum core prerequisites:

- a writable local checkout of the repo on a Windows-accessible filesystem
- Visual Studio 2022 discoverable by `vswhere.exe`
- the MSVC C++ toolchain and Visual Studio bundled CMake support
- PowerShell for running the managed scripts in [`scripts/`](../scripts/)

Optional prerequisites:

- `python` on `PATH` if you want the GeoTIFF, raster-weather, GRIB, LANDFIRE, or LFPS preprocessing workflows
- a local Unreal Engine 5.7 install if you want the validated Unreal build and smoke path
- WSL plus a Windows PowerShell 7 executable callable from WSL if you want Linux-side editing with Windows-native builds

Important repo assumptions:

- the repo scripts discover Visual Studio through `scripts\Resolve-VisualStudioTools.ps1`
- the core scripts use Visual Studio's bundled `cmake.exe`, `ctest.exe`, and `MSBuild.exe`
- the optional GIS installer writes into whichever Python environment is active when `scripts\install_gis_deps.ps1` is invoked

## What Counts As A Successful First Setup

For the core repo, a first successful setup is complete when all of these pass:

- `scripts\configure.ps1`
- `scripts\build.ps1 -Configuration Debug`
- `scripts\test.ps1 -Configuration Debug`
- `scripts\prepare_landscape.ps1 -Configuration Debug`
- `scripts\ingest_smoke.ps1 -Configuration Debug`
- `scripts\protocol_smoke.ps1 -Configuration Debug`
- `scripts\smoke_demo.ps1 -Configuration Debug`

You do not need Python GIS dependencies or Unreal just to reach that baseline.

## Core Bring-Up

### 1. Configure

Run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
```

What this does:

- locates the current Visual Studio installation through `vswhere`
- resolves Visual Studio's bundled `cmake.exe`
- generates the build tree for the default `vs2022` preset

Success looks like:

- the command exits cleanly
- `out\build\vs2022\` exists
- CMake reports the Visual Studio generator without errors

If this step fails, fix the toolchain first. Typical root causes:

- `vswhere.exe was not found`
- `No Visual Studio installation was discovered by vswhere`
- `The Visual Studio bundled cmake.exe was not found`

Those failures mean the Visual Studio install is incomplete or not in the standard location the repo expects.

### 2. Build

Run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
```

What this does:

- builds the core library and the repo-owned executables under the `Debug` preset

Success looks like:

- the command exits cleanly
- these outputs exist under `out\build\vs2022\bin\Debug\`:
  - `wildfire_tests.exe`
  - `wildfire_ingest_smoke.exe`
  - `wildfire_bridge.exe`
  - `wildfire_protocol_client.exe`
  - `wildfire_demo.exe`
  - `wildfire_benchmark.exe`

If you are working from WSL, this is still the step that should go through `pwsh.exe` rather than a native Linux toolchain.

### 3. Run The Repo-Owned Tests

Run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
```

What this does:

- runs the CTest preset aligned with the `Debug` build output

Success looks like:

- `100% tests passed`
- `0 tests failed`

If this fails immediately because an executable cannot be found, rerun the build step first.

If this fails after you tried running build and test in parallel, rerun them sequentially. The Windows output tree is not meant to be rebuilt and executed concurrently against the same `wildfire_tests.exe`.

### 4. Run The First End-To-End Ingest Check

Run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
```

What this does:

- builds the checked-in vegetation fixture into a runtime landscape package
- loads that package together with the checked-in weather fixture
- advances the engine and reports a deterministic ingest digest

Success looks like:

- `prepare_landscape.ps1` prints `LANDSCAPE_PACKAGE_READY`
- `ingest_smoke.ps1` prints `digest=d90591dcdc092a2c`

Useful output locations:

- generated package: `out\prepared_landscape\Debug\ingest_sample\landscape\landscape.manifest`
- default weather fixture: `data\fixtures\ingest_sample\weather.csv`

This is the first full offline-to-runtime loop in the repo.

### 5. Run The Bridge / Protocol Smoke Path

Run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug
```

What this does:

- starts the authoritative bridge on an ephemeral port
- waits for the bridge to announce readiness
- connects the reference CLI client
- exercises the protocol handshake, attach, ping/pong, command submission, and frame path

Success looks like:

- bridge output includes `BRIDGE_READY`
- bridge output includes `BRIDGE_SESSION_ACCEPTED`
- client output includes `PROTOCOL_CLIENT_SUCCESS`

Useful output locations:

- bridge logs: `out\protocol_smoke\bridge.log`
- client logs: `out\protocol_smoke\client.log`

If this step fails with a missing `BRIDGE_READY` or `PROTOCOL_CLIENT_SUCCESS`, the first thing to check is whether the `Debug` build is current and whether the bridge/client binaries exist under `out\build\vs2022\bin\Debug\`.

### 6. Run The Standalone Demo Smoke

Run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
```

What this does:

- runs the `wildfire_demo` executable directly
- advances a built-in smoke scenario to completion

Success looks like:

- repeated `[frame]` output while the run advances
- a final `Summary:` block
- `sim time: 720.00 s` in that summary

This is the smallest direct executable surface in the repo, separate from the bridge and Unreal layers.

### 7. Optional Benchmark Sanity Check

Run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -List
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2
```

Success looks like:

- the first command prints the available scenario names
- the second command prints `BENCHMARK` lines
- if `-Repeat` is used, repeated runs do not trigger a determinism failure

This is useful once the core bring-up is already green and you want to confirm the benchmark surface is healthy too.

## Optional Python GIS And Data-Preparation Bring-Up

You only need this section if you plan to use raw GeoTIFF, raster-weather, GRIB, GFS/NOMADS, HRRR/NOMADS, LANDFIRE, bundle, or LFPS preparation workflows.

### 1. Activate The Python Environment You Actually Want

`scripts\install_gis_deps.ps1` installs into the active Python environment. If you use Conda, venv, or a system Python, activate that environment first before running the installer.

### 2. Install The GIS Dependencies

Run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
```

Success looks like:

- `GIS_DEPS_READY rasterio=<version>`

If this fails because `python` is missing, fix the Python environment first. The script assumes a working interpreter on `PATH`.

### 3. Validate One Landscape Prep Path

Run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_geotiff.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_geotiff\Debug\ingest_sample\landscape\landscape.manifest
```

Success looks like:

- `GEOTIFF_SOURCE_READY`
- `LANDSCAPE_PACKAGE_READY`
- `digest=d90591dcdc092a2c`

That proves the raw-raster preprocessing seam can reproduce the same runtime landscape digest as the checked-in direct fixture.

### 4. Validate One Weather Prep Path

Run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_raster.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_raster\Debug\ingest_sample\weather\weather.manifest
```

Success looks like:

- `RASTER_WEATHER_READY`
- `digest=81ab3321ce84a3af`

That proves the generalized weather-raster seam is working.

### 5. More Advanced Data Workflows

Once the simple GIS checks are green, use the shorter command reference in [`../README.md`](../README.md) plus the contract notes in [`landscape_weather_ingest.md`](../reference/landscape_weather_ingest.md) for:

- the paired canonical and custom entrypoints in [`ingest_workflows.md`](ingest_workflows.md)
- canonical provider-backed landscape prep
- canonical provider-backed weather prep
- custom local landscape fuelmap plus terrain prep
- custom local weather prep

Drop down to the lower-level contract notes only when you need a provider-specific or format-specific option beyond the wrappers.

For first-time setup, do not start there. Get the core loop and at least one simple GIS path green first.

## Optional Unreal Bring-Up

You only need this section if you plan to work on the repo-owned Unreal demo client.

Prerequisites:

- a local Unreal Engine 5.7 install reachable through `-EngineRoot <your-unreal-root>`, or already aligned with the Unreal script default
- the core bridge binaries already built through the normal `scripts\build.ps1` path

### 1. Build The Validated Unreal Target

Run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build_unreal_client.ps1 -ClientConfiguration Development
```

Add `-EngineRoot <your-unreal-root>` if your local Unreal install is not already aligned with the script default.

Success looks like:

- the command exits cleanly
- no `Build.bat was not found` error

### 2. Run The End-To-End Unreal Smoke Path

Run:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development
```

Add `-EngineRoot <your-unreal-root>` here as well when the scripts should target a non-default local Unreal install.

Success looks like:

- bridge log includes `BRIDGE_SESSION_ACCEPTED`
- bridge log includes `BRIDGE_COMMAND_ACCEPTED`
- Unreal log includes `Wildfire connected`
- Unreal log includes `Wildfire render update`
- Unreal log includes `Wildfire command ack`
- Unreal log includes `Wildfire smoke success`

Useful output locations:

- bridge log: `out\unreal_smoke\bridge.log`
- Unreal log: `out\unreal_smoke\unreal.log`

The validated Unreal surface is the editor-target smoke path only. Packaged game-target validation remains deferred.

For deeper Unreal notes, use [`unreal_client.md`](../reference/unreal_client.md).

## Common First-Run Failure Cases

### Visual Studio Discovery Fails

Typical error text:

- `vswhere.exe was not found`
- `No Visual Studio installation was discovered by vswhere`
- `The Visual Studio bundled cmake.exe was not found`

Meaning:

- the machine does not have the expected Visual Studio 2022 install, or the C++ toolchain components are incomplete

### `python` Or `rasterio` Fails In GIS Setup

Typical symptom:

- `scripts\install_gis_deps.ps1` fails before printing `GIS_DEPS_READY`

Meaning:

- the intended Python environment is not active
- `python` is not on `PATH`
- package installation failed inside that environment

### WSL Users Try To Use A Native Linux Toolchain

Symptom:

- build commands do not match the documented `vs2022` outputs
- Windows binaries under `out\build\vs2022\` are missing

Meaning:

- you drifted away from the repo's validated Windows-first build path

Fix:

- keep editing in WSL if you want, but route the managed scripts through `pwsh.exe`

### Build And Test Were Run In Parallel

Symptom:

- linker contention around `wildfire_tests.exe`
- stale or inconsistent test execution during a rebuild

Fix:

- rerun `scripts\build.ps1 -Configuration Debug`
- then rerun `scripts\test.ps1 -Configuration Debug`
- keep those two steps sequential for the shared Windows output tree

### Unreal Smoke Cannot Find The Engine

Typical error text:

- `Build.bat was not found at ...`
- `UnrealEditor-Cmd.exe was not found at ...`

Meaning:

- the Unreal scripts are still pointing at their default engine root instead of your local install

Fix:

- pass `-EngineRoot <your-unreal-root>` to the Unreal scripts

## Where To Go Next

Once first-time setup is green, the most useful follow-on docs are:

- short command reference: [`../README.md`](../README.md)
- toolchain and validation notes: [`toolchain_and_determinism.md`](../reference/toolchain_and_determinism.md)
- ingest contracts and preparation formats: [`landscape_weather_ingest.md`](../reference/landscape_weather_ingest.md)
- protocol semantics: [`messaging_protocol.md`](../reference/messaging_protocol.md)
- Unreal workflow: [`unreal_client.md`](../reference/unreal_client.md)
- module-by-module docs index: [`../README.md`](../README.md#module-docs)

If you only need one sentence of guidance: get the core loop green first, then add GIS, then add Unreal.
