# MIT License And Third-Party Notices Plan

## Overview

This slice converts the earlier dependency audit into release-facing repository artifacts:

- add a top-level MIT license for repository-authored materials
- add a top-level third-party notices file
- make the Unreal boundary explicit so the repo can be mostly MIT without pretending Unreal Engine is covered by that license

## Scope

Included:

- top-level [`../LICENSE`](../LICENSE)
- top-level [`../THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md)
- root and Unreal-facing documentation updates that clarify the Unreal licensing boundary
- audit-doc refresh so the current repo state is reflected accurately
- `AGENTS.md` current workstream and handoff updates

Deferred:

- a fully generated machine-readable SBOM
- a bundled archive of every transitive Rasterio wheel license file
- any change to toolchain telemetry defaults

Excluded:

- relicensing external engines or tools
- changing runtime behavior
- modifying packaging scripts for release bundling

## Design Decisions And Rationale

- Use a normal top-level MIT [`../LICENSE`](../LICENSE) so repository-authored code and docs have an explicit license.
- Use a human-readable top-level [`../THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md) instead of burying the important exceptions in the audit doc.
- Keep `ue_client/` in the repository but document that Unreal Engine itself remains external and separately licensed.
- Avoid overclaiming that "everything in the repo" is MIT by explicitly calling out third-party tools, optional GIS dependencies, and the Unreal boundary.

## Implementation Details With Concrete File Paths

- add [`../LICENSE`](../LICENSE) with MIT terms
- add [`../THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md)
- update [`../README.md`](../README.md) with a license and release-scope section
- update [`../ue_client/README.md`](../ue_client/README.md) and [`../ue_client/README.dev.md`](../ue_client/README.dev.md)
- update [`unreal_client.md`](unreal_client.md) with the Unreal licensing boundary
- update [`dependency_license_and_telemetry_audit.md`](dependency_license_and_telemetry_audit.md) so it matches the post-license state
- update [`../AGENTS.md`](../AGENTS.md)

## Testing Strategy

- inspect the changed docs directly for scope clarity
- run `git diff --check`
- verify the worktree is clean after commit

## Implementation Checklist

- [x] Add top-level MIT `LICENSE`
- [x] Add top-level `THIRD_PARTY_NOTICES.md`
- [x] Update root README with release-scope guidance
- [x] Update Unreal-facing docs to separate repo-owned code from Unreal Engine itself
- [x] Refresh the dependency audit doc so its findings reflect the new repo state
- [x] Update `AGENTS.md` current workstream and handoff

## Documentation Updates

- add [`../LICENSE`](../LICENSE)
- add [`../THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md)
- update [`../README.md`](../README.md)
- update [`../ue_client/README.md`](../ue_client/README.md)
- update [`../ue_client/README.dev.md`](../ue_client/README.dev.md)
- update [`unreal_client.md`](unreal_client.md)
- update [`dependency_license_and_telemetry_audit.md`](dependency_license_and_telemetry_audit.md)
- update [`../AGENTS.md`](../AGENTS.md)

## Current Status

Completed as a docs-and-licensing slice.

Checkpoint commit:

- `f387d08` (`Add MIT license and third-party notices`)

## Validation Evidence

- `git diff --check`: passed
