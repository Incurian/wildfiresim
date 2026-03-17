# Planning SOP

This document defines how planning docs should be written and maintained in `wildfiresim`.

Use it to keep multi-step work concrete, scoped, and easy to resume after compaction or handoff.

## Purpose

Planning docs in this repo should do three things:

- turn high-level goals into a bounded implementation slice
- record the design decisions and affected files before code drifts
- preserve the exact validation and documentation expectations for the slice

The point is not ceremony. The point is to make non-trivial work resumable, auditable, and harder to derail with scope creep.

## When To Create Or Update A Plan

Create or update a plan when:

- the work will touch multiple files or subsystems
- the work changes model behavior, public interfaces, or validation expectations
- the work has meaningful deferred or excluded scope that should be stated explicitly
- the work will likely span more than one editing pass or handoff

Skip a formal plan only for genuinely small, local edits where the shape and validation path are obvious.

## Plan Types

Use one of these patterns:

- Global roadmap doc:
  - use when changing overall sequencing, major milestones, or repo-wide priorities
  - keep it stable and dependency-ordered rather than date-driven
- Focused slice plan:
  - use for concrete implementation slices
  - name it `docs/plans/YYYY-MM-DD_<slice>_plan.md`
  - examples for this repo:
    - `docs/plans/2026-03-15_verified_fuel_catalog_plan.md`
    - `docs/plans/2026-03-15_spotting_calibration_plan.md`
    - `docs/plans/2026-03-15_landfire_importer_plan.md`

Most work in this repo should use focused slice plans.

## Naming And Scope Rules

- Use lowercase snake case after the date.
- Name the slice by outcome, not by internal mood words like `cleanup` or `misc`.
- Keep a focused plan narrow enough that one validated slice can plausibly complete it.
- State deferred and excluded work explicitly so the plan does not silently become a roadmap.
- If the work grows beyond the original slice, update the plan before continuing rather than letting the code outrun the doc.

## Required Plan Sections

Every focused slice plan should include these sections.

### Overview

State the slice in 1-2 paragraphs:

- what problem is being solved
- why this slice exists now
- how it connects to the current architecture or roadmap

### Scope

Break scope into three lists:

- Included
- Deferred
- Excluded

This is mandatory. The phased plans in `D:\spaceswarm\docs` stay readable because each slice makes the boundary explicit.

### Design Decisions And Rationale

Record the important choices before implementation sprawls:

- what approach is being used
- why it is preferred over obvious alternatives
- what constraint or invariant it preserves
- what tradeoff it accepts

If a choice affects determinism, runtime cost, calibration confidence, or downstream integrations, say so directly.

### Implementation Details

Name the concrete files, APIs, data structures, and docs expected to change.

Use real file paths, not vague module descriptions.

For this repo, good examples look like:

- `include/wf/fuel.hpp`, `src/fuel.cpp`
- `include/wf/weather.hpp`, `src/weather.cpp`
- `include/wf/engine.hpp`, `src/engine.cpp`
- `examples/demo_main.cpp`
- `docs/reference/MODEL_NOTES.md`, `README.md`, `AGENTS.md`

### Testing Strategy

State the exact validation surface expected for the slice.

Examples:

- build the repo with CMake
- add or run targeted regression tests
- run the demo with a documented scenario or command schedule
- compare summary metrics or exported frame data against a pinned baseline
- validate importer output with a checked-in sample raster or fixture

Do not write generic placeholders like "run tests" if no test suite exists yet.

### Implementation Checklist

Use checkbox items for the main steps in the slice.

Rules:

- write outcome-oriented items, not vague reminders
- keep them coarse enough to survive implementation changes
- update them while the work is in progress
- include at least one explicit checkpoint or commit item for non-trivial slices so validated work does not sit uncommitted for long
- when the slice is done, the checklist should reflect reality

### Documentation Updates

List the docs that must be updated if the slice lands.

For `wildfiresim`, likely candidates are:

- `AGENTS.md`
- `README.md`
- `docs/reference/MODEL_NOTES.md`
- `docs/reference/CODEX_HANDOVER.md`
- the plan doc itself

## Optional Sections

Add these when they provide real value:

- Current Status
- Validation Evidence
- Risks
- Open Questions
- Follow-on Work

Use them when a slice is active, risky, or likely to be handed off midstream.

## Authoring Principles

Keep these patterns from the reference phased plans:

- order work by dependency, not by calendar estimate
- prefer one validated slice per plan
- write the boundary between now and later with discipline
- tie every claim of improvement to a concrete validation path
- name specific files and interfaces so the plan can guide implementation directly
- keep the rationale honest about what is still approximate, heuristic, or deferred

For this repo specifically:

- call out when a change is scientific fidelity work versus realtime-engineering work
- say whether the slice preserves the current active-band raster architecture or intentionally changes it
- say whether the slice affects determinism or stochastic behavior, especially for spotting
- say what source of truth is being used for fuel, weather, terrain, or historical validation data

## Execution Rules

While implementing a planned slice:

- update the checklist as work progresses
- revise the scope section if the slice meaningfully changes
- add a `Current Status` section if the work spans multiple sessions
- document the exact validation command or smoke path once it is known
- update `AGENTS.md` handoff pointers in the same edit when creating a new focused plan
- create checkpoint commits at validated slice boundaries instead of letting multiple completed sub-slices accumulate only in the worktree

If the plan is abandoned or superseded, say so in the plan or handoff instead of silently leaving stale guidance behind.
Completed, rejected, and superseded focused plans should move to `docs/.archive/` once the active references have been refreshed.

## Validation Expectations

Planning docs should push the repo toward repeatable validation, not just demo confidence.

Use these rules:

- model changes should aim for numerical, deterministic, or fixture-based evidence
- demo runs are useful smoke coverage, but they are not enough for claims of improved accuracy by themselves
- importer or data-pipeline work should leave behind a reproducible sample input and output check
- performance-sensitive work should record the measured runtime impact or explicitly state that it was not measured
- if the slice cannot leave behind automation yet, the plan should still pin the manual validation path precisely

## Documentation And Handoff Rules

When a new focused plan is created:

- add it to `## Current Workstream` in `AGENTS.md`
- add it to `## Current Handoff` in `AGENTS.md`
- update the plan as the slice progresses
- refresh the handoff when the slice lands or stalls
- add commit/checkpoint expectations to the plan checklist when the slice is likely to span multiple substantial edits
- keep the active copy under `docs/plans/` while the slice is live
- move the plan to `docs/.archive/` when it becomes completed history
- because `docs/.archive/` is gitignored for new scratch/history files, prefer archival by moving an already tracked plan there

If the slice changes core modeling assumptions or public engine surfaces, also update:

- `docs/reference/MODEL_NOTES.md`
- `docs/reference/CODEX_HANDOVER.md`
- `README.md`

## Focused Slice Template

Use this as the default starting point:

```md
# <Slice Title>

## Overview

<1-2 paragraphs describing the slice, its goal, and why it exists now.>

## Scope

Included:

- ...

Deferred:

- ...

Excluded:

- ...

## Design Decisions And Rationale

- ...

## Implementation Details

- `path/to/file`: ...

## Testing Strategy

- ...

## Implementation Checklist

- [ ] ...
- [ ] ...

## Documentation Updates

- update `AGENTS.md` handoff and workstream pointers
- update any affected developer or model docs
```

## Practical Guidance For This Repo

If you are unsure what the next plan should be, start with the highest-priority unresolved item from [`../reference/CODEX_HANDOVER.md`](../reference/CODEX_HANDOVER.md) and turn that into a focused slice.

Right now the most obvious candidates are:

- verified standard fuel catalog replacement
- spotting calibration against historical incidents
- LANDFIRE-style landscape and weather importers
- regression harness and fixture creation

Plan first, then implement.
