# Wildfire UE Client

This project is the minimal Unreal 5.7 demo client for `wildfiresim`.

Validated workflow:

```powershell
powershell -ExecutionPolicy Bypass -File ..\scripts\build_unreal_client.ps1 -ClientConfiguration Development
powershell -ExecutionPolicy Bypass -File ..\scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development
```

Quick facts:

- engine root: `D:\UE571`
- project file: `WildfireUEClient.uproject`
- authoritative sim path: external bridge only
- render surface: front samples via instanced spheres
- operator inputs: `I` ignite ahead, `O` dozer ahead, `P` ping

See [`../docs/unreal_client.md`](../docs/unreal_client.md) for the full workflow, smoke markers, and current limitations.
