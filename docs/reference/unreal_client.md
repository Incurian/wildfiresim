# Unreal Client Workflow

## Overview

Phase 4 adds the first repo-owned Unreal 5.7 demo client under `ue_client/`. The client is intentionally thin: it connects to the authoritative bridge, consumes the Phase 3 JSON-lines protocol, renders front samples with built-in engine primitives, and sends a small command set back to the sim.

The validated Phase 4 surface is the editor target plus the headless smoke path. Unreal is not a second simulation authority.

## Licensing Boundary

The repo-owned source under `ue_client/` is maintained in this repository, but Unreal Engine itself is separate software from Epic.

- this repository's top-level MIT [`../../LICENSE`](../../LICENSE) applies to repository-authored files unless noted otherwise
- Unreal Engine binaries, source, editor tools, and packaged-runtime components are not included in this repository and are not relicensed by that MIT grant
- building or running the Unreal client requires a separate Unreal Engine installation under Epic's terms
- if you want a clean MIT release bundle, keep Unreal Engine and any Unreal-built packaged client outside that bundle

## Toolchain

- Unreal engine root: pass `-EngineRoot <your-unreal-root>` to the managed scripts when your local install is not already aligned with the script default
- compiler/toolchain family: Unreal 5.7 + VS2022/MSVC
- project file: `ue_client/WildfireUEClient.uproject`
- managed scripts: `scripts/build_unreal_client.ps1`, `scripts/smoke_unreal_client.ps1`

## Managed Commands

Build the validated editor target:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build_unreal_client.ps1 -ClientConfiguration Development
```

Add `-EngineRoot <your-unreal-root>` when your local Unreal install is not already aligned with the script default.

Run the end-to-end headless smoke path:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development
```

Add `-EngineRoot <your-unreal-root>` here as well when the scripts should target a non-default local Unreal install.

Optional standalone game-target build:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build_unreal_client.ps1 -ClientConfiguration Development -IncludeGameTarget
```

The standalone target is not part of the Phase 4 acceptance gate. In this environment it has shown an Unreal/toolchain-side internal compiler failure in engine code, so packaged validation remains deferred.

## Smoke Contract

`smoke_unreal_client.ps1` starts a repo-owned bridge on an ephemeral port, waits for `BRIDGE_READY`, launches `UnrealEditor-Cmd.exe` against `WildfireUEClient.uproject`, and requires these markers before success:

- bridge: `BRIDGE_SESSION_ACCEPTED`
- bridge: `BRIDGE_COMMAND_ACCEPTED`
- Unreal: `Wildfire connected`
- Unreal: `Wildfire render update`
- Unreal: `Wildfire command ack`
- Unreal: `Wildfire smoke success`

Logs land under `out/unreal_smoke/`.

## Runtime Controls

The client subsystem supports these command-line overrides:

- `-WfHost=<ipv4>`
- `-WfPort=<port>`
- `-WfResponseTimeoutMs=<ms>`
- `-WfAutoConnect`
- `-WfNoAutoConnect`
- `-WfSmoke`

Default settings live in `UWildfireClientSettings`.

## Interaction Surface

The minimal observer pawn binds:

- `I`: submit an `ignite_point` command ahead of the camera
- `O`: submit a `dozer_line` command ahead of the camera
- `P`: send `ping`

The render actor uses `UInstancedStaticMeshComponent` with `/Engine/BasicShapes/Sphere.Sphere` to visualize front samples.

## Important Implementation Notes

- The bridge protocol is newline-delimited JSON. Unreal must emit condensed single-line JSON messages; pretty-printed multi-line JSON breaks the wire framing.
- The client is session-owned by `UWildfireClientSubsystem`, so smoke validation and ordinary runtime behavior use the same connection path.
- The Unreal smoke path intentionally uses repo-local output paths and ephemeral bridge ports to reduce cross-workspace conflicts on the shared machine.

## Known Limits

- no terrain rendering or tile-payload visualization yet
- no production UI/HUD or operator workflow polish yet
- no packaged-client validation requirement in Phase 4
- no local simulation authority inside Unreal
- Unreal Engine remains a separately licensed dependency outside the repo's MIT scope

## V2 Direction

The intended `v2` direction is to keep the current thin-client authority model, but have the same normalized ingest pipeline also feed Unreal world-building artifacts for:

- terrain through Unreal Landscape inputs derived from the normalized elevation package
- vegetation through PCG or PCG Biome inputs derived from normalized fuel and canopy data
- bounded weather-driven visuals derived from the same normalized weather timeline family used by the sim

That work should branch after normalization, not by teaching Unreal to parse provider data directly. The detailed program and phase breakdown now live in [`../roadmap/v2_unreal_world_pipeline.md`](../roadmap/v2_unreal_world_pipeline.md) and its linked phase docs.
