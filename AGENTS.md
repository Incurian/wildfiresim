# Wildfire Simulation Agent Guide

`AGENTS.md` is the canonical agent document for this repo.

- Keep stable repo guidance here.
- Keep the most recent checkpoint in [`## Current Handoff`](#current-handoff).
- When architecture, workflow, validation expectations, or planning conventions change, update this file in the same slice.

## Project Overview

`wildfiresim` is a realtime wildfire spread engine built around a tiled raster landscape, active-band signed-distance front tracking, suppression overlays, and transport-agnostic frame streaming.

- Status: Phase 0 engineering guardrails are now in place alongside the working engine and demo; the repo has managed scripts, CTest coverage, synthetic fixtures, a benchmark runner, and baseline CI, but it does not yet have verified fuel tables, real-data ingest, messaging, or an Unreal client
- Primary goal: preserve realtime interaction on consumer hardware while upgrading scientific fidelity, validation quality, and downstream integration surfaces
- Core areas: spread kernel, fuel/moisture modeling, suppression and ignition command ingestion, snapshot/frame export, validation/benchmark tooling, and future transport or Unreal integration
- Canonical design constraints currently come from [`CODEX_HANDOVER.md`](CODEX_HANDOVER.md), [`MODEL_NOTES.md`](MODEL_NOTES.md), and the roadmap under [`docs/`](docs/)

## Current Repo State

The repository currently contains:

- [`docs/`](docs/): roadmap, planning SOP, toolchain notes, and focused phase plans
- [`scripts/`](scripts/): managed configure/build/test/smoke/benchmark entrypoints for Visual Studio users
- `include/wf/`: public API, math/grid helpers, weather, commands, fuel catalog, streaming, snapshot types, validation helpers, and engine interfaces
- `src/`: geometry helpers, weather/moisture updates, fuel catalog implementation, validation support, and the wildfire engine kernel
- `tools/`: benchmark runner and benchmark scenario definitions
- `tests/`: repo-owned test harness, unit/integration coverage, and synthetic fixture builders
- `examples/`: the `wildfire_demo` sanity-check executable
- [`.github/workflows/windows-cmake.yml`](.github/workflows/windows-cmake.yml): baseline configure/build/test CI
- [`README.md`](README.md): developer-facing project overview and workflow
- [`MODEL_NOTES.md`](MODEL_NOTES.md): modeling assumptions, simplifications, and recommended upgrades
- [`CODEX_HANDOVER.md`](CODEX_HANDOVER.md): full one-file architecture and source snapshot for continuity
- [`AGENTS.md`](AGENTS.md): repo workflow contract and live handoff

Known current gaps:

- the fuel catalog is still approximate rather than verified against a standard source
- there are still no LANDFIRE-style importers, bridge runtime, or Unreal demo client
- historical calibration and case-study regression work have not started yet

## Canonical Design Invariants

These rules come from the handover and current implementation and should remain true unless the docs are intentionally revised:

- The wildfire engine is the sole authority for fire state, arrival times, suppression overlays, and published frame data.
- Use SI units throughout the engine and name quantities with units where ambiguity is possible.
- Keep static landscape inputs separate from dynamic fields and separate both from transient per-step scratch or derived values.
- The tiled raster plus active-band signed-distance architecture is the current performance baseline; do not replace it casually.
- Interactive interventions must flow through the command path (`submit(...)`) instead of mutating engine state ad hoc from external callers.
- Transport or client integration must stay decoupled from the core engine; `submit(...)`, `attachRealtimeSink(...)`, and `buildFrameDelta(...)` are the current integration seam.
- Realtime usability is a hard constraint. Accuracy upgrades should justify their runtime and complexity cost.
- The current fuel catalog is category-compatible with Scott/Burgan families but is not yet a verified standard transcription.
- Spotting remains a lightweight stochastic event model, not a full ember transport solver.
- Moisture remains a fast timelag model, not a full Nelson-style moisture solver.
- There is no coupled atmosphere, plume, or CFD model in the current architecture.

## Architecture

Primary implementation roots:

- `include/wf/types.hpp`, `include/wf/grid.hpp`, `include/wf/geometry.hpp`: shared math, geometry, and grid primitives
- `include/wf/weather.hpp`, `src/weather.cpp`: weather timeline interpolation and moisture-field updates
- `include/wf/fuel.hpp`, `src/fuel.cpp`: fuel model definitions and the approximate FBFM40-family catalog
- `include/wf/commands.hpp`: ignition and suppression command model
- `include/wf/snapshot.hpp`, `include/wf/streaming.hpp`: outbound frame and realtime sink surfaces
- `include/wf/validation.hpp`, `src/validation.cpp`: state digests and benchmark-report formatting
- `include/wf/engine.hpp`, `src/engine.cpp`: landscape loading, command application, active-tile solve, spotting, overlays, and summary/frame extraction
- `tests/support/wf_fixture_builders.*`: synthetic fixture setup reused by tests and benchmarks
- `tools/wf_benchmark_main.cpp`, `tools/wf_benchmark_scenarios.*`: performance harness surfaces
- `examples/demo_main.cpp`: current smoke/demo path and example external usage

## Reference Docs

Detailed references currently live here:

- [`CODEX_HANDOVER.md`](CODEX_HANDOVER.md): authoritative one-file handoff, architecture summary, next-step roadmap, and current source snapshot
- [`MODEL_NOTES.md`](MODEL_NOTES.md): modeling assumptions, included features, simplifications, and recommended upgrades
- [`docs/wildfire_sim_development_plan.md`](docs/wildfire_sim_development_plan.md): canonical repo-level roadmap from the current engine baseline to a validated realtime closed loop
- [`docs/2026-03-15_phase0_engineering_guardrails_plan.md`](docs/2026-03-15_phase0_engineering_guardrails_plan.md): completed Phase 0 slice plan and validation record
- [`docs/toolchain_and_determinism.md`](docs/toolchain_and_determinism.md): MSVC/CMake workflow, compile defaults, and benchmark snapshot
- [`docs/planning_sop.md`](docs/planning_sop.md): repo standard for roadmap and focused slice plans
- [`README.md`](README.md): build workflow and high-level module map

When in doubt, prefer the handover for architecture semantics, `MODEL_NOTES.md` for scientific caveats, `docs/wildfire_sim_development_plan.md` for sequencing and milestone intent, `docs/toolchain_and_determinism.md` for workflow and baseline measurements, and `docs/planning_sop.md` for planning shape.

## Ops Notes

Useful current commands:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug
```

Operational notes:

- The managed scripts locate Visual Studio's bundled `cmake.exe` and `ctest.exe`, so they work even when those tools are not on `PATH`.
- `WF_ENABLE_OPENMP` remains opt-in because the current handover notes that enabling OpenMP by default was not a clear win in this environment.
- For later Unreal-aligned work, use `D:\spaceswarm\docs\unreal_lessons_learned.md` and `D:\spaceswarm\ue_client\README.md` as baseline workflow references.
- The aligned local Unreal engine root for future work is `D:\UE571`.
- Do not force-kill processes that were not started in this session, especially Unreal Engine processes that may belong to another active workspace.

## Standard Operating Procedures

### Agent Initiative

- Agents should proactively maintain the current handoff at the bottom of this file.
- Surface branch, worktree state, validation status, and next gate without waiting to be asked.
- Ask before turning one-off preferences into permanent SOP text.
- Distinguish discussion mode from execution mode.
- For non-trivial implementation work, discuss architecture and slice shape first, then execute with reasonable initiative once direction is clear.
- Continue executing through the active planned slice until a real user decision, missing external dependency, or high-risk ambiguity blocks progress; do not pause only to ask whether to proceed.

### Documentation

When changing behavior or project direction:

- Update [`AGENTS.md`](AGENTS.md) when workflow, repo structure, planning conventions, or validation expectations change.
- Update [`README.md`](README.md) when the developer workflow or project layout changes.
- Update [`MODEL_NOTES.md`](MODEL_NOTES.md) when modeling assumptions, simplifications, calibration status, or next-upgrade guidance change.
- Update [`CODEX_HANDOVER.md`](CODEX_HANDOVER.md) when architecture contracts, public engine surfaces, or the high-level roadmap materially drift from the current snapshot.
- Update [`docs/wildfire_sim_development_plan.md`](docs/wildfire_sim_development_plan.md) when phase ordering, milestone scope, or the closed-loop target changes.
- Update [`docs/toolchain_and_determinism.md`](docs/toolchain_and_determinism.md) when build/runtime conventions or benchmark baselines materially change.
- Update [`docs/planning_sop.md`](docs/planning_sop.md) if the repo's planning process changes.
- Record temporary breakages or known limitations if they cannot be fixed immediately.

### Planning

For non-trivial features, create or update a plan doc under [`docs/`](docs/).

Use this rule:

- If the work changes the global roadmap, update [`docs/wildfire_sim_development_plan.md`](docs/wildfire_sim_development_plan.md).
- If the work is a narrower slice, create a focused plan such as `docs/YYYY-MM-DD_<slice>_plan.md`.
- When creating a focused plan doc, add it to both `## Current Workstream` and `## Current Handoff` in the same edit so it remains discoverable after compaction.

Minimum plan sections:

- Overview
- Scope: included, deferred, excluded
- Design decisions and rationale
- Implementation details with concrete file paths
- Testing strategy
- Implementation checklist
- Documentation updates

Optional plan sections:

- Current status
- Validation evidence
- Risks or open questions

Update the plan incrementally while the work is in progress.

### Engineering

- Keep units explicit in names and interfaces when ambiguity is possible.
- Prefer one clear implementation path over duplicate model variants unless the second path is intentional and documented.
- Keep canonical state separate from scratch or derived values.
- Keep transport, UI, and future client integration concerns out of the core spread kernel.
- Preserve deterministic ordering in command application, active-tile rebuilds, event generation, and summary extraction where feasible.
- Prefer targeted numerical regressions, historical fixtures, or deterministic checks over visual confidence alone.
- Introduce parallelism only after the single-threaded order of operations is stable and measurable.
- Delete dead code and unused includes.
- Do not revert unrelated local changes.
- Keep branches focused and commit in logical units. On a new repo, create the initial commit as soon as the first validated slice lands instead of letting validated work accumulate uncommitted.

### Edit Reliability

- Prefer small, single-file patches over large multi-file edits when practical.
- Re-read a file immediately before patching if it may have changed since the last read.
- For new files or heavily rewritten files, prefer a full-file write over a fragile context-heavy patch.
- If `apply_patch` fails with a sandbox or refresh error, switch to the `shell_command` tool and write the full file with PowerShell `Set-Content` instead of burning turns on repeated patch retries.
- When using the `shell_command` write fallback, call out explicitly in commentary that the file is being written via a PowerShell here-string plus `Set-Content` so the user can recognize the tool path.
- Avoid overlapping edits to the same file from multiple concurrent actions.
- Do not force-kill processes that were not started in this session unless the user explicitly asks for that intervention.
- Record recurring tool or sandbox edit failures here if they become stable enough to warrant a repo-specific workaround.

### Validation

Current reality:

- managed configure/build/test/smoke/benchmark commands exist under [`scripts/`](scripts/)
- the repo-owned bootstrap test suite is wired into CTest
- the Windows CI workflow lives at [`.github/workflows/windows-cmake.yml`](.github/workflows/windows-cmake.yml)
- the repo now has a working benchmark runner, synthetic fixture layer, and deterministic state-digest seam in addition to the original demo executable

Validation expectations:

- Use the repo's managed entrypoints first; do not normalize ad hoc raw tool invocations into the workflow.
- Core modeling changes should add focused numerical, deterministic, or fixture-based regression coverage.
- Fuel, moisture, spotting, and suppression changes should validate the claimed behavior with something stronger than a visual demo when possible.
- Importer or external-integration changes should include a documented smoke path and at least one checked-in sample fixture or reproducible input.
- If a change affects runtime cost, record the observed performance impact in the plan, toolchain notes, or handoff.

Known caveats in this environment:

- OpenMP is optional and should not be enabled by default without evidence that it helps.
- The current benchmark and regression layer is built on synthetic fixtures, not historical incident baselines yet.
- Verified fuel tables, real-data ingest, and Unreal integration remain future phases.

### Live Surfaces

Treat these as live validation surfaces once their implementations exist:

- the core engine library
- the `wildfire_demo` executable
- the `wildfire_benchmark` executable
- the inbound command path through `submit(...)`
- the outbound realtime sink path through `attachRealtimeSink(...)`
- the pull-style synchronization path through `buildFrameDelta(...)`
- future transport or Unreal bridge layers

If a change affects any of the above, document the exact validation path used in the handoff.

## Debugging Playbook

Use this fallback when a recurring regression resurfaces:

- spread-rate drift or numerical changes that were not intended
- command-application ordering bugs for ignition or suppression inputs
- spotting behavior that changes materially between revisions
- performance regressions that break realtime expectations
- frame/publication issues affecting downstream consumers

Minimum evidence to capture:

- landscape geometry and cell-size assumptions
- engine config values, especially `tile_cells`, `active_band_m`, dt limits, moisture cadence, and feature toggles
- fuel catalog version or parameter source
- weather timeline inputs and moisture initialization assumptions
- ignition, perimeter, and suppression command inputs around the failing window
- summary metrics or frame samples before and after the first observed divergence
- build flags and whether OpenMP was enabled
- state digest or benchmark line when the regression affects a named fixture or benchmark scenario

When investigating:

1. Verify the exact landscape, fuel catalog, weather inputs, engine config, and command schedule used in the failing run.
2. Reproduce the issue with the smallest fixture or benchmark setup that still shows the problem.
3. Add a focused regression or fixture for the failing shape before patching.
4. Prefer a stable lower-layer fix over another tuning shim.

## Execution Tracking And Handoff SOP

- Keep stable guidance above and the live checkpoint in [`## Current Handoff`](#current-handoff).
- When writing a new handoff, append a new `### YYYY-MM-DD - <slice>` block under `## Current Handoff`, then prune the previous block in the same edit so only the latest handoff remains.
- Each handoff should include branch, active slice, relevant plans or docs, baseline head, validation status, and next gate.
- Keep plan docs updated while implementation moves.
- When disconnected or compacted, resume from `## Current Handoff` first, then reconcile the referenced plan checklist before new edits.
- Keep a final `## Scratch Pad` section at the very end of this file for immediate status notes.
- Treat the scratch pad as append-only in normal use: prefer appending a new note over rewriting prior scratch entries so it can be updated quickly without rereading the existing pad first.
- At checkpoints, commits, or handoff refreshes, clean up older scratch-pad entries so the remaining tail stays short and focused on the current immediate task.
- When spawning Codex subagents, explicitly instruct them to avoid escalated or sandbox-bypass commands unless the task actually requires them.

## Current Workstream (2026-03-15)

For continuity on the current effort, start from:

- Architecture baseline: [`CODEX_HANDOVER.md`](CODEX_HANDOVER.md)
- Modeling baseline: [`MODEL_NOTES.md`](MODEL_NOTES.md)
- Master roadmap: [`docs/wildfire_sim_development_plan.md`](docs/wildfire_sim_development_plan.md)
- Toolchain baseline: [`docs/toolchain_and_determinism.md`](docs/toolchain_and_determinism.md)
- Completed Phase 0 baseline: [`docs/2026-03-15_phase0_engineering_guardrails_plan.md`](docs/2026-03-15_phase0_engineering_guardrails_plan.md)
- Planning workflow: [`docs/planning_sop.md`](docs/planning_sop.md)
- Canonical repo contract: [`AGENTS.md`](AGENTS.md)

The current roadmap still breaks down into these major phases:

- engineering guardrails and performance harness
- verified fuel catalog and data provenance
- landscape and weather ingest pipeline
- messaging contract, bridge runtime, and reference client
- minimal Unreal demo client
- calibration and bounded fidelity upgrades
- performance scaling and operational hardening
- optional planning and ensemble backends after the realtime path is trustworthy

Phase 0 is complete locally. The next non-trivial engineering step should be a focused Phase 1 plan for the verified fuel catalog and data-provenance slice.

## Current Handoff

### 2026-03-15 - phase 0 complete

- Branch: `master`
- Active user instruction:
  - continue executing until Phase 0 is complete or a real blocker requires user intervention or a user decision
  - minor user interruptions for status or clarification should not stop forward execution
  - do not force-kill processes that were not started in this session, especially Unreal Engine processes
  - when Unreal-aligned work arrives later, use `D:\spaceswarm\docs\unreal_lessons_learned.md` and `D:\spaceswarm\ue_client\README.md` as the first local references
- Previous baseline head:
  - none; this repo started the slice with no commits
- Active slice:
  - complete Phase 0 engineering guardrails and performance harness work
- Plan and reference docs:
  - [`docs/2026-03-15_phase0_engineering_guardrails_plan.md`](docs/2026-03-15_phase0_engineering_guardrails_plan.md)
  - [`docs/wildfire_sim_development_plan.md`](docs/wildfire_sim_development_plan.md)
  - [`docs/toolchain_and_determinism.md`](docs/toolchain_and_determinism.md)
  - [`CODEX_HANDOVER.md`](CODEX_HANDOVER.md)
  - [`MODEL_NOTES.md`](MODEL_NOTES.md)
  - [`AGENTS.md`](AGENTS.md)
- Implemented locally:
  - Visual Studio 2022 / CMake presets and managed PowerShell workflow scripts
  - repo-owned CTest harness with geometry, weather, fuel-catalog, engine-smoke, and validation tests
  - synthetic fixture builders and a named benchmark runner with state digests
  - Windows CI workflow for configure/build/test
  - workflow, toolchain, and roadmap docs updated to reflect the validated Phase 0 baseline
  - `.gitignore` added so local build outputs no longer pollute the worktree
- Focused validation passed:
  - `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
  - `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
  - `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
  - `powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug`
  - `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`
  - observed benchmark snapshot in this environment:
    - `small_smoke`: about `1269.75 ms`, digest `e52444b0a946b6be`
    - `interactive_medium`: about `12552.47 ms`, digest `76c2aa1227d8d647`
    - `acreage_stress`: about `28757.31 ms`, digest `eb1bd95634ff4628`
- Residual note:
  - the fuel catalog is still approximate, importer work has not started, and no messaging or Unreal client slices have landed yet
  - historical calibration and historical-perimeter regression fixtures remain future work
- Next gate:
  - create the focused Phase 1 plan for verified fuel catalog and data provenance work
  - use the Phase 0 test, smoke, and benchmark baselines to measure the impact of that next slice

## Scratch Pad

2026-03-15 10:02 America/Chicago
phase 0 is complete and validated locally
next immediate task: create the Phase 1 verified fuel catalog plan or cut the initial commit if the user wants a checkpoint first
