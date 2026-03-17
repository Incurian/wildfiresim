## Overview

Add a consistent pair of module entrypoint docs across the repo:

- `README.md` for user-facing navigation and common workflows
- `README.dev.md` for developer-facing architecture, ownership, and maintenance notes

The goal is not to redesign the module structure. It is to make the existing top-level areas easier to navigate for both consumers and maintainers.

## Scope

### Included

- document the top-level modules that already anchor the repo layout:
  - `include/`
  - `src/`
  - `scripts/`
  - `tools/`
  - `tests/`
  - `examples/`
  - `data/`
  - `docs/`
  - `ue_client/`
- align the existing `ue_client/README.md` with the same convention
- add root navigation links to the new module docs
- update `AGENTS.md` so the new documentation convention is visible in the handoff

### Deferred

- per-file or per-class API reference generation
- screenshots, diagrams, or published docs tooling
- splitting the core engine into additional physical submodules

### Excluded

- code behavior changes
- build-system refactors
- moving files between modules

## Design Decisions And Rationale

### Use `README.md` plus `README.dev.md`

This keeps the common case conventional while still providing a clearly named maintainer doc beside it. It avoids inventing a new top-level docs taxonomy for each module.

### Document existing top-level boundaries

The repo already teaches users to think in terms of `include`, `src`, `scripts`, `tools`, `tests`, `data`, `docs`, `examples`, and `ue_client`. The documentation should reinforce that structure rather than introduce alternate “conceptual modules”.

### Keep user-facing docs task-oriented

The user-facing readmes should answer:

- what this module is for
- when someone should come here
- which files or commands matter first

### Keep developer-facing docs maintenance-oriented

The developer-facing readmes should answer:

- how the module is organized
- what invariants or conventions matter here
- how changes in this module are usually validated

## Implementation Details

Planned file work:

- add `README.md` and `README.dev.md` under:
  - `include/`
  - `src/`
  - `scripts/`
  - `tools/`
  - `tests/`
  - `examples/`
  - `data/`
  - `docs/`
- update `ue_client/README.md`
- add `ue_client/README.dev.md`
- update root [`README.md`](README.md) to link the module docs and explain the convention
- update [`AGENTS.md`](AGENTS.md) current workstream and handoff references

## Testing Strategy

- verify every documented module has both files present
- verify root navigation points at the right relative paths
- review for consistency with the current build, ingest, protocol, and Unreal workflows

## Validation Evidence

- module doc-pair presence check:
  - `OK include`
  - `OK src`
  - `OK scripts`
  - `OK tools`
  - `OK tests`
  - `OK examples`
  - `OK data`
  - `OK docs`
  - `OK ue_client`
- root navigation sanity check:
  - `README.md` now includes a `## Module Docs` index pointing at each module pair

## Implementation Checklist

- [x] create focused plan doc
- [x] add current workstream and handoff references in `AGENTS.md`
- [x] add user-facing readmes for each top-level module
- [x] add developer-facing readmes for each top-level module
- [x] align `ue_client/README.md` with the same module-doc convention
- [x] update the root `README.md` with module-doc navigation
- [x] sanity-check links and file presence

## Documentation Updates

- [`README.md`](README.md)
- [`AGENTS.md`](AGENTS.md)
- module docs listed above
