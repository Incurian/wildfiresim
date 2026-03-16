# Unreal Client Module

`ue_client/` is the minimal Unreal 5.7 demo client for `wildfiresim`.

Use this module when you need:

- the repo-owned visualization client
- the managed Unreal editor build and smoke workflow
- the bridge-connected operator demo surface

Validated workflow:

```powershell
powershell -ExecutionPolicy Bypass -File ..\scripts\build_unreal_client.ps1 -ClientConfiguration Development
powershell -ExecutionPolicy Bypass -File ..\scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development
```

Add `-EngineRoot <your-unreal-root>` to either command when the scripts should target a non-default local Unreal install.

Quick facts:

- engine root: pass `-EngineRoot <your-unreal-root>` to the managed scripts if your local Unreal install is not already aligned with the script default
- project file: [`WildfireUEClient.uproject`](WildfireUEClient.uproject)
- authoritative sim path: external bridge only
- render surface: front samples via instanced spheres
- operator inputs: `I` ignite ahead, `O` dozer ahead, `P` ping

See [`../docs/unreal_client.md`](../docs/unreal_client.md) for the fuller workflow and [`README.dev.md`](README.dev.md) for module-maintenance notes.
