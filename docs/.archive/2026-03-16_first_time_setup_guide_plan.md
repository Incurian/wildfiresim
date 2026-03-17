## Overview

Add a detailed first-time setup and end-to-end onboarding guide for developers on a fresh machine.

The guide should cover the recommended Windows-first workflow, the validated WSL editing pattern, the minimum core validation chain, optional GIS and Unreal follow-on steps, and concrete success markers for each checkpoint.

## Scope

### Included

- a dedicated first-time setup guide under [`docs/`](../docs/)
- explicit prerequisites and shell selection guidance
- a recommended first successful validation sequence using managed scripts
- expected success markers and output locations for each core checkpoint
- optional next steps for GIS-backed preprocessing and Unreal validation
- common first-run failure cases and where to look next
- root and module-level doc links that make the guide discoverable

### Deferred

- changing any build, test, GIS, or Unreal script behavior
- rewriting the existing short-form command reference sections
- broader product/user documentation outside developer onboarding

### Excluded

- runtime or build-system code changes
- new validation surfaces beyond documenting the existing ones
- roadmap reprioritization

## Design Decisions And Rationale

### Use a dedicated guide instead of overloading `README.md`

The root README should stay as the short command reference and architecture overview. A first-time setup guide needs more context, more caveats, and more success criteria than the README should carry inline.

### Keep the first successful path fixture-backed

The first-time guide should use the repo's deterministic fixture-backed scripts so new developers can verify the environment without depending on external provider availability, live LFPS jobs, or custom local data.

### Keep Windows-first execution explicit

The repo is still validated through the Windows PowerShell entrypoints. WSL is a supported editing surface, but the guide should direct first-time users to the Windows-first command path so Visual Studio discovery and output locations stay canonical.

### Make optional layers clearly optional

Python GIS and Unreal are important surfaces, but they should be presented as follow-on validation, not as required blockers for the first successful core engine setup.

## Implementation Details

Touched surfaces:

- new onboarding guide:
  - [`docs/first_time_setup.md`](first_time_setup.md)
- focused slice record:
  - [`docs/2026-03-16_first_time_setup_guide_plan.md`](2026-03-16_first_time_setup_guide_plan.md)
- repo entrypoints:
  - [`README.md`](../README.md)
  - [`docs/README.md`](README.md)
  - [`scripts/README.md`](../scripts/README.md)
- canonical agent handoff:
  - [`AGENTS.md`](../AGENTS.md)

## Testing Strategy

- review the managed scripts and existing workflow docs so the guide uses only validated command shapes and real success markers
- verify that the new guide is linked from the root README and docs index
- run `git diff --check` after the doc edits

## Current Status

The guide is now drafted locally and linked from the repo entrypoints most likely to be used by a first-time developer:

- [`README.md`](../README.md)
- [`docs/README.md`](README.md)
- [`scripts/README.md`](../scripts/README.md)

The content now documents:

- minimum core prerequisites
- the ordered core validation chain
- expected success markers and output locations
- optional GIS and Unreal follow-on setup
- common first-run failure cases

## Implementation Checklist

- [x] create the dedicated first-time setup guide
- [x] link the guide from the root README
- [x] link the guide from the docs module index
- [x] link the guide from the scripts module README
- [x] update `AGENTS.md` current workstream and handoff for this docs slice
- [x] review the resulting doc diff for consistency
- [x] run doc-focused validation and commit the slice

## Validation Evidence

- the new guide content was reviewed against the managed script implementations in [`scripts/`](../scripts/)
- `README.md`, `docs/README.md`, and `scripts/README.md` now all link to [`docs/first_time_setup.md`](first_time_setup.md)
- `git diff --check` passed after the doc edits

## Documentation Updates

- [`docs/first_time_setup.md`](first_time_setup.md)
- [`README.md`](../README.md)
- [`docs/README.md`](README.md)
- [`scripts/README.md`](../scripts/README.md)
- [`AGENTS.md`](../AGENTS.md)
