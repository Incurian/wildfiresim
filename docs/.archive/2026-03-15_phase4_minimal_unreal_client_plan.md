# Phase 4 Minimal Unreal Demo Client Plan

## Overview

This slice delivers the first repo-owned Unreal client for `wildfiresim`. The goal is not a polished product surface. The goal is a thin Unreal 5.7 runtime that can connect to the authoritative Phase 3 bridge, receive live fire updates, visualize the active front in a usable way, and submit a small set of intervention commands back to the sim.

The slice stays intentionally narrow and performance-aware. Unreal remains a client of the existing bridge protocol, not a second simulation authority or a content-heavy visualization stack. The design is now source-controlled, buildable, and smoke-validated from the aligned local UE 5.7 toolchain.

## Scope

Included:

- create a source-owned Unreal 5.7 client project under `ue_client/`
- add runtime and editor targets plus a `WildfireUEClient` runtime module
- add Unreal-side protocol/socket client code for the Phase 3 JSON-line bridge contract
- add a subsystem-owned connection/session path with command-line configurable host and port
- add a minimal observer game mode and pawn for camera movement plus a small operator command surface
- add lightweight visualization for live front samples using built-in engine primitives instead of a heavy asset pipeline
- add a headless smoke path that proves connect, frame consumption, render-surface update, and command acknowledgement
- add managed Unreal build and smoke scripts aligned with the local `D:\UE571` toolchain
- document the Unreal workflow, smoke markers, and current limits

Deferred:

- packaged-client validation
- richer HUD or debug UI beyond log markers and minimal runtime status
- tile-payload rendering or terrain visualization beyond the front-sample surface
- higher-polish interaction workflows, materials, or asset-driven presentation
- protocol extensions beyond what the current bridge already exposes

Excluded:

- local simulation authority inside Unreal
- one-actor-per-cell or other per-cell render architectures
- a Blueprint-first networking stack that duplicates the C++ protocol path
- authentication, persistence, or deployment concerns
- production-ready art/content workflow

## Design Decisions And Rationale

- Keep the Unreal client as a thin Phase 3 protocol consumer. The authoritative engine remains outside Unreal, and all interaction still flows through the bridge message contract.
- Use a subsystem-owned session path so smoke coverage and ordinary runtime behavior share the same connection lifecycle.
- Use built-in engine primitives for the first render surface. This keeps the slice source-controlled, low-risk, and easy to validate headlessly before any asset pipeline exists.
- Render front samples rather than per-cell state. The current bridge already publishes bounded front-sample data, and that is enough to prove the live loop without demanding tile-payload streaming.
- Use log markers plus bridge-side acceptance evidence for smoke success. Unreal wrapper exit alone is not sufficient proof in this environment.
- Build against the verified local `D:\UE571` Unreal 5.7 installation so the toolchain stays aligned with the rest of the local Unreal workflow.
- Make the editor target the default managed build surface. The Phase 4 success condition is the editor-driven smoke loop, not a packaged game build.
- Treat Unreal and other heavyweight local tools as shared infrastructure with the parallel `D:\spaceswarm` workspace. Use timeless decision theory for deconfliction: choose actions that remain safe under symmetry, prefer ephemeral ports and repo-local outputs, and never kill processes that were not started in this session.

## Implementation Details

- `ue_client/WildfireUEClient.uproject`: repo-owned Unreal project definition
- `ue_client/Config/DefaultEngine.ini`, `ue_client/Config/DefaultGame.ini`: default module/game-mode settings
- `ue_client/Source/WildfireUEClient.Target.cs`, `ue_client/Source/WildfireUEClientEditor.Target.cs`: runtime/editor targets
- `ue_client/Source/WildfireUEClient/WildfireUEClient.Build.cs`: module dependencies
- `ue_client/Source/WildfireUEClient/Public/WildfireClientSettings.h`, `.../Private/WildfireClientSettings.cpp`: developer settings for host/port/render behavior
- `ue_client/Source/WildfireUEClient/Public/WildfireProtocol.h`, `.../Private/WildfireProtocol.cpp`: Unreal-side JSON-lines helpers for protocol v1
- `ue_client/Source/WildfireUEClient/Public/WildfireNetworkClient.h`, `.../Private/WildfireNetworkClient.cpp`: TCP session and line-buffer handling
- `ue_client/Source/WildfireUEClient/Public/WildfireClientSubsystem.h`, `.../Private/WildfireClientSubsystem.cpp`: session lifecycle, frame ingestion, smoke-state tracking, and command submission
- `ue_client/Source/WildfireUEClient/Public/WildfireObserverGameMode.h`, `.../Private/WildfireObserverGameMode.cpp`: minimal game mode
- `ue_client/Source/WildfireUEClient/Public/WildfireObserverPawn.h`, `.../Private/WildfireObserverPawn.cpp`: minimal movement and input-triggered command submission
- `ue_client/Source/WildfireUEClient/Public/WildfireRenderActor.h`, `.../Private/WildfireRenderActor.cpp`: live front-sample visualization surface
- `ue_client/Source/WildfireUEClient/Public/WildfireUEClient.h`, `.../Private/WildfireUEClient.cpp`: module/log category bootstrap
- `scripts/build_unreal_client.ps1`: managed Unreal build entrypoint; editor target by default, optional game target via `-IncludeGameTarget`
- `scripts/smoke_unreal_client.ps1`: managed bridge + Unreal headless smoke path
- `docs/unreal_client.md`: Unreal workflow, smoke markers, controls, and runtime limits
- `ue_client/README.md`: client quickstart and repo-local notes
- `README.md`, `AGENTS.md`, `CODEX_HANDOVER.md`, `docs/toolchain_and_determinism.md`: workflow and status refresh

## Testing Strategy

- keep `scripts\test.ps1 -Configuration Debug` green so the core repo-owned harness still passes
- keep `scripts\protocol_smoke.ps1 -Configuration Debug` green so the pre-Unreal bridge path stays valid
- build Unreal with `scripts\build_unreal_client.ps1 -ClientConfiguration Development`
- run `scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development` and require:
  - bridge log markers proving an accepted session and accepted command
  - Unreal log markers proving connection, render-surface update, command acknowledgement, and smoke success
- treat standalone game-target builds as optional follow-on work, not a Phase 4 gate

## Current Status

- Phase 4 implementation is complete locally
- the Unreal client now connects to the authoritative bridge, renders front samples, submits commands, and exits cleanly after smoke success
- the critical protocol integration fix was condensed single-line JSON serialization so the Unreal client respects the JSON-lines framing contract
- standalone game-target validation remains deferred because it is outside the minimal slice and has shown an Unreal/toolchain-side compiler failure in this environment

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\build_unreal_client.ps1 -ClientConfiguration Development`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development`
- protocol smoke markers: `BRIDGE_READY`, `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `PROTOCOL_CLIENT_SUCCESS`
- Unreal smoke markers: `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `Wildfire connected`, `Wildfire render update`, `Wildfire command ack`, `Wildfire smoke success`

## Implementation Checklist

- [x] Create the focused Phase 4 plan and record it in `AGENTS.md`
- [x] Refresh `AGENTS.md` and `CODEX_HANDOVER.md` so Phase 3 is marked complete and Phase 4 is the active slice
- [x] Checkpoint the validated Phase 1-3 baseline in git before Unreal implementation expands the worktree further
- [x] Add the repo-owned Unreal project, targets, module, settings, and protocol/network client scaffold
- [x] Add the subsystem-owned runtime path plus minimal observer and render surfaces
- [x] Add managed Unreal build and smoke scripts
- [x] Run core and Unreal validation and record the results
- [ ] Create a post-validation checkpoint commit for the completed Unreal slice

## Documentation Updates

- update `AGENTS.md` handoff and workstream pointers
- update `README.md` with the Unreal client workflow
- update `CODEX_HANDOVER.md` summary sections for the Unreal client surface
- update `docs/toolchain_and_determinism.md` with Unreal build/smoke commands and observed results
- add `docs/unreal_client.md`
- add `ue_client/README.md`
