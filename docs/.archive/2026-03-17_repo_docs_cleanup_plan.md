# Repo Docs Cleanup Plan

## Overview

This slice cleans up the repository layout so the repo root contains only true root-level files and `docs/` has a clearer structure for active references, onboarding guides, process notes, and archived slice history.

## Scope

Included:

- move root-only engineering notes into `docs/reference/`
- split active docs into `docs/guides/`, `docs/reference/`, `docs/roadmap/`, and `docs/process/`
- add `docs/.archive/` for completed slice plans and older historical docs
- add `docs/.archive/` to `.gitignore`
- update active references across repo docs and module readmes
- update repo planning and handoff conventions to match the new structure

Deferred:

- full historical link repair inside every archived plan doc
- any content rewrite beyond what the new layout requires for navigation and continuity

Excluded:

- runtime, build, test, or tool behavior changes
- removal of tracked archived history from git

## Design Decisions And Rationale

- Keep the repo root minimal. `README.md`, `AGENTS.md`, `LICENSE`, and similar root-level files stay; detailed architecture and model notes move under `docs/reference/`.
- Separate active docs by purpose:
  - `docs/guides/` for onboarding
  - `docs/reference/` for stable technical references
  - `docs/roadmap/` for repo-level sequencing
  - `docs/process/` for contribution and planning process
  - `docs/plans/` for active slice plans
- Move completed slice plans and older dated records into `docs/.archive/` so active docs stay readable.
- Add `docs/.archive/` to `.gitignore` so newly created archive-only scratch/history files do not create routine worktree noise.

## Implementation Details With Concrete File Paths

- move the former root `CODEX_HANDOVER.md` into [`../reference/CODEX_HANDOVER.md`](../reference/CODEX_HANDOVER.md)
- move the former root `MODEL_NOTES.md` into [`../reference/MODEL_NOTES.md`](../reference/MODEL_NOTES.md)
- move active docs into:
  - [`../guides/`](../guides/)
  - [`../reference/`](../reference/)
  - [`../roadmap/`](../roadmap/)
  - [`../process/`](../process/)
- move completed dated docs into [`../.archive/`](../.archive/)
- update [`../../README.md`](../../README.md), [`../../AGENTS.md`](../../AGENTS.md), module readmes, and docs indexes
- update [`../process/planning_sop.md`](../process/planning_sop.md) so future active plans live under `docs/plans/` and completed plans move to `docs/.archive/`

## Testing Strategy

- inspect the resulting root and docs tree
- use `rg` to find stale active references to moved docs
- run `git diff --check`

## Implementation Checklist

- [x] Create target docs folders
- [x] Move root and active docs into the new structure
- [x] Move completed dated docs into `docs/.archive/`
- [x] Update active references and indexes
- [x] Update planning/process guidance
- [ ] Update `AGENTS.md` current workstream and handoff
- [x] Add archive ignore rule
- [ ] Validate diff hygiene and commit

## Documentation Updates

- update [`../../README.md`](../../README.md)
- update [`../../AGENTS.md`](../../AGENTS.md)
- update [`../README.md`](../README.md)
- update [`../README.dev.md`](../README.dev.md)
- update [`../process/planning_sop.md`](../process/planning_sop.md)

## Current Status

Structure and reference updates are in place; final handoff refresh and archive move remain.
