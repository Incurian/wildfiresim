# Unreal Client Module

`ue_client/` is the minimal Unreal 5.7 demo client for `wildfiresim`.

Licensing boundary:

- the repo-owned files under `ue_client/` are part of this repository
- Unreal Engine itself is separate software from Epic and is not included or relicensed by this repo's MIT [`../LICENSE`](../LICENSE)
- building or running this client requires a separate Unreal Engine installation under Epic's terms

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

See [`../docs/reference/unreal_client.md`](../docs/reference/unreal_client.md) for the fuller workflow and [`README.dev.md`](README.dev.md) for module-maintenance notes.
