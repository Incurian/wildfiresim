# Release Repo Hygiene Plan

## Overview

This slice cleans up release-facing repository hygiene after the documentation restructure and README refresh. The main goal is to remove internal-only agent state from the release surface, replace any public references that depend on it, and add the small amount of repo metadata that makes a release checkout more robust.

## Scope

Included:

- stop tracking `AGENTS.md` and ignore it as a local-only file
- remove active public-doc references that assume `AGENTS.md` is part of the release tree
- add missing release-facing repo metadata where it materially helps a public checkout
- run the managed validation chain appropriate for a release-hygiene sweep

Deferred:

- roadmap items that remain intentionally unimplemented
- any packaged Unreal validation or additional live-service validation beyond the existing bounded surfaces

Excluded:

- core engine or tool behavior changes unless a true release blocker is discovered

## Design Decisions And Rationale

- `AGENTS.md` is useful for local agent workflow, but it is not part of the public release surface. Ignoring it locally and removing it from version control keeps the release tree cleaner.
- Public docs should not depend on internal agent handoff files. Replace those references with public-facing docs such as `CONTRIBUTING.md`, `docs/process/planning_sop.md`, and `docs/plans/README.md`.
- Add only the missing repo metadata that clearly improves release readiness. Avoid speculative release bureaucracy.

## Implementation Details With Concrete File Paths

- update `.gitignore`
- stop tracking `AGENTS.md`
- add `CONTRIBUTING.md`
- add `.gitattributes`
- update `docs/README.md`, `docs/README.dev.md`, `docs/process/planning_sop.md`, `docs/plans/README.md`, and any module docs that still reference `AGENTS.md`

## Testing Strategy

- scan active docs for stale `AGENTS.md` references
- run `git diff --check`
- run the managed Windows-first validation chain from WSL:
  - `scripts/build.ps1 -Configuration Debug`
  - `scripts/test.ps1 -Configuration Debug`
  - `scripts/ingest_smoke.ps1 -Configuration Debug`
  - `scripts/protocol_smoke.ps1 -Configuration Debug`

## Implementation Checklist

- [x] Add release-facing metadata and remove public dependency on `AGENTS.md`
- [x] Stop tracking `AGENTS.md` and ignore it locally
- [x] Validate doc hygiene
- [x] Run managed release sweep validation
- [ ] Archive the plan and commit

## Documentation Updates

- update `README.md` if release-facing navigation changes
- update `docs/README.md`
- update `docs/README.dev.md`
- update `docs/process/planning_sop.md`

## Current Status

Release-facing cleanup and validation are complete; archival and commit remain.
