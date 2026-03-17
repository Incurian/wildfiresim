# Unreal Client Developer Notes

This module is intentionally a thin client over the external bridge.

Licensing boundary:

- the repo-owned module code in `ue_client/` can be maintained as ordinary repository source
- Unreal Engine itself is not part of this repository and is not relicensed by the repo's MIT [`../LICENSE`](../LICENSE)
- any packaged Unreal-based product remains a separate licensing surface from the core MIT repo

## Structure

- `WildfireUEClient.uproject`: Unreal project root
- `Source/`: runtime module and target definitions
- `Config/`: project configuration
- `Content/`: demo assets and maps

## Invariants

- The Unreal client is not the simulation authority. It consumes frames and sends commands through the bridge.
- Keep the client small enough to remain a validation and demo surface rather than a second engine implementation.
- Preserve the managed workflow through [`../scripts/build_unreal_client.ps1`](../scripts/build_unreal_client.ps1) and [`../scripts/smoke_unreal_client.ps1`](../scripts/smoke_unreal_client.ps1).

## Current Validation Surface

- editor target build
- headless smoke loop proving bridge connect, frame consumption, command acknowledgement, and clean exit

Packaged game-target validation is still deferred and has shown an Unreal/toolchain-side compiler failure in this local environment.

## Related Docs

- [`../docs/reference/unreal_client.md`](../docs/reference/unreal_client.md)
- [`../README.md`](../README.md)
- [`../CONTRIBUTING.md`](../CONTRIBUTING.md)
