# README Front Page Refresh Plan

## Overview

This slice turns the root `README.md` into a true repository front page instead of a combined front page, operator runbook, and validation snapshot. The current README already contains useful technical detail, but much of it belongs in a stable reference doc that developers can reach from the front page rather than in the front page itself.

The goal is to preserve the useful detail while making the root entrypoint easier to scan for a first-time visitor on GitHub.

## Scope

Included:

- inventory the current root `README.md` and identify content that should move into a separate reference doc
- create a new reference doc that preserves the heavier technical snapshot currently living in the root README
- rewrite the root `README.md` to be more user-facing and front-page oriented
- update docs indexes and agent handoff pointers for the new reference doc and the README role change

Deferred:

- broader content rewrites in other module readmes unless the new README links require them
- any new validation runs beyond doc-quality checks for this documentation-only slice

Excluded:

- runtime, build, test, or tooling behavior changes
- roadmap reprioritization

## Design Decisions And Rationale

- Keep the root `README.md` focused on orientation, capabilities, status, setup entrypoints, and repo boundaries. It should read well on GitHub for a new reader.
- Preserve the more detailed current-status, workflow, layout, and validation snapshot material in a separate stable reference doc under `docs/reference/`.
- Link outward instead of duplicating: setup details belong in `docs/guides/first_time_setup.md`, script inventories in `scripts/README.md`, and deeper validation notes in `docs/reference/toolchain_and_determinism.md`.

## Implementation Details With Concrete File Paths

- add a new reference doc under `docs/reference/` for the preserved README technical material
- rewrite `README.md`
- update `docs/README.md` and `docs/README.dev.md` to include the new reference doc
- update `AGENTS.md` current workstream and handoff

## Testing Strategy

- read the rewritten README for front-page clarity and link quality
- scan active docs for stale references to moved README content
- run `git diff --check`

## Implementation Checklist

- [x] Capture the heavy technical README content in a separate reference doc
- [x] Rewrite the root README as a user-facing GitHub front page
- [x] Update docs indexes and agent references
- [ ] Validate doc hygiene and commit

## Documentation Updates

- update `README.md`
- update `docs/README.md`
- update `docs/README.dev.md`
- update `AGENTS.md`

## Current Status

Content split is in place; validation, archival, and handoff refresh remain.
