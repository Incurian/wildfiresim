# Wildfire Simulation Engine

`wildfiresim` is a realtime wildfire spread engine focused on interactive simulation over large raster landscapes. It pairs a performance-first core solver with offline data-prep tooling, a network bridge, and a thin Unreal demo client.

The project is optimized for a practical middle ground: more realistic behavior than a toy fire spread demo, without drifting into models that are structurally incompatible with realtime use on consumer hardware.

## What It Does

- simulates wildfire spread over tiled raster landscapes with active-band signed-distance front tracking
- accepts live ignition and suppression commands through a stable engine command path
- ingests preprocessed landscape and weather packages, including optional GIS-backed preparation workflows
- exposes the sim through a versioned JSON-line TCP bridge
- ships a repo-owned Unreal 5.7 demo client for bridge-backed visualization and operator messaging
- includes repo-owned smoke tests, benchmarks, fixtures, and managed build scripts

## Current Status

The repo has a working, validated closed loop across:

- core engine build and test coverage
- landscape and weather ingest
- benchmark and deterministic digest surfaces
- bridge and reference client messaging
- Unreal editor-target build and headless smoke validation

The main deferred areas are broader weather-provider coverage, fully live LFPS submit smoke, packaged Unreal validation, and longer-horizon calibration and historical validation work.

For the deeper technical snapshot, validated surfaces, and recent local benchmark notes, see [project_snapshot.md](/mnt/e/wildfiresim/docs/reference/project_snapshot.md).

## Quick Start

If this is your first time bringing up the repo, start with [first_time_setup.md](/mnt/e/wildfiresim/docs/guides/first_time_setup.md).

The shortest validated core path is:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
```

WSL is a validated editing surface, but the canonical build and test flow from WSL still goes through Windows PowerShell so Visual Studio discovery stays consistent. Use the pattern documented in [first_time_setup.md](/mnt/e/wildfiresim/docs/guides/first_time_setup.md) and [scripts/README.md](/mnt/e/wildfiresim/scripts/README.md).

## Architecture At A Glance

- `core engine`: authoritative fire state, command application, suppression overlays, summaries, and frame deltas
- `data prep`: offline landscape and weather tooling that normalizes raw or provider-specific inputs into runtime manifests
- `bridge`: versioned newline-delimited JSON messaging over TCP for external clients
- `Unreal client`: thin visualization and operator surface on top of the bridge, not a second simulation authority

If you want the detailed architecture and current file map, use [CODEX_HANDOVER.md](/mnt/e/wildfiresim/docs/reference/CODEX_HANDOVER.md). If you want modeling caveats and simplifications, use [MODEL_NOTES.md](/mnt/e/wildfiresim/docs/reference/MODEL_NOTES.md).

## Data And Integrations

The current data pipeline supports:

- paired canonical-source and custom-data prep entrypoints for landscape and weather workflows
- aligned Arc ASCII landscape packages
- scalar weather CSV timelines
- gridded weather manifests
- optional rasterio-backed raw GeoTIFF and raster-weather preprocessing
- bounded GRIB, GFS/NOMADS, and HRRR/NOMADS weather preparation
- provider-specific LANDFIRE preparation, including bundle autodiscovery and LFPS archive or live-service flows

The current downstream integration surfaces are:

- direct engine use through the public C++ API
- the bridge and reference protocol client
- the Unreal demo client

Start with these docs for deeper details:

- ingest workflows: [ingest_workflows.md](/mnt/e/wildfiresim/docs/guides/ingest_workflows.md)
- ingest contracts: [landscape_weather_ingest.md](/mnt/e/wildfiresim/docs/reference/landscape_weather_ingest.md)
- protocol contract: [messaging_protocol.md](/mnt/e/wildfiresim/docs/reference/messaging_protocol.md)
- Unreal workflow: [unreal_client.md](/mnt/e/wildfiresim/docs/reference/unreal_client.md)
- toolchain and validation notes: [toolchain_and_determinism.md](/mnt/e/wildfiresim/docs/reference/toolchain_and_determinism.md)

## Repo Guide

- [CONTRIBUTING.md](/mnt/e/wildfiresim/CONTRIBUTING.md): public contribution workflow and validation expectations
- [scripts/](/mnt/e/wildfiresim/scripts/README.md): managed build, validation, prep, and Unreal entrypoints
- [tools/](/mnt/e/wildfiresim/tools/README.md): repo-owned executables and Python prep tools
- [include/](/mnt/e/wildfiresim/include/README.md): public engine interfaces
- [src/](/mnt/e/wildfiresim/src/README.md): engine and runtime implementation
- [tests/](/mnt/e/wildfiresim/tests/README.md): regression and integration coverage
- [docs/](/mnt/e/wildfiresim/docs/README.md): guides, references, roadmap, process notes, and archived slice history

Each top-level module includes a user-facing `README.md` and a developer-facing `README.dev.md`.

## License And Unreal Boundary

Repository-authored code, scripts, and docs are MIT-licensed under [LICENSE](/mnt/e/wildfiresim/LICENSE).

Important boundary:

- the repo-owned source under [ue_client/](/mnt/e/wildfiresim/ue_client/README.md) is part of this repository
- Unreal Engine itself is separate software from Epic and is not relicensed by this repo
- if you want a clean MIT-only release bundle, keep Unreal Engine and any Unreal-built packaged client outside that bundle

See [THIRD_PARTY_NOTICES.md](/mnt/e/wildfiresim/THIRD_PARTY_NOTICES.md) and [dependency_license_and_telemetry_audit.md](/mnt/e/wildfiresim/docs/reference/dependency_license_and_telemetry_audit.md) for the full dependency and telemetry boundary.

## Roadmap

The active roadmap lives in [wildfire_sim_development_plan.md](/mnt/e/wildfiresim/docs/roadmap/wildfire_sim_development_plan.md). The current emphasis is on keeping the realtime loop trustworthy while expanding data coverage, integration maturity, and validation depth in a disciplined way.

The next Unreal-facing milestone after the current thin-client `v1` loop is the shared world pipeline in [v2_unreal_world_pipeline.md](/mnt/e/wildfiresim/docs/roadmap/v2_unreal_world_pipeline.md), which now includes a detailed phased implementation plan for terrain, vegetation, weather visuals, and end-to-end validation.
