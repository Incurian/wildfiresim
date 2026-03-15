# Wildfire Simulation Agent Guide

`AGENTS.md` is the canonical agent document for this repo.

- Keep stable repo guidance here.
- Keep the most recent checkpoint in [`## Current Handoff`](#current-handoff).
- When architecture, workflow, validation expectations, or planning conventions change, update this file in the same slice.

## Project Overview

`wildfiresim` is a realtime wildfire spread engine built around a tiled raster landscape, active-band signed-distance front tracking, suppression overlays, and transport-agnostic frame streaming.

- Status: Phase 0 engineering guardrails, the Phase 1 verified fuel catalog, the Phase 2 landscape/weather ingest slice, the Phase 3 messaging/bridge slice, the Phase 4 minimal Unreal client slice, and the first Phase 5 terrain wind correction slice are now in place alongside the working engine and demo; the repo has managed scripts, CTest coverage, synthetic fixtures, a benchmark runner, baseline CI, a checked-in Scott/Burgan source table with provenance notes, a bounded Arc ASCII/CSV ingest path, checked-in importer fixtures, a versioned JSON-line bridge protocol, a validated reference client, a repo-owned Unreal 5.7 demo client with managed editor-build and smoke workflows, and a bounded terrain-aware wind exposure / lee-shelter correction in the core spread path
- Primary goal: preserve realtime interaction on consumer hardware while upgrading scientific fidelity, validation quality, and downstream integration surfaces
- Core areas: spread kernel, fuel/moisture modeling, suppression and ignition command ingestion, snapshot/frame export, validation/benchmark tooling, and future transport or Unreal integration
- Canonical design constraints currently come from [`CODEX_HANDOVER.md`](CODEX_HANDOVER.md), [`MODEL_NOTES.md`](MODEL_NOTES.md), and the roadmap under [`docs/`](docs/)

## Shared Machine Coordination

There are currently two Codex agents working on this machine in `D:\spaceswarm` and `E:\wildfiresim`.

Treat Unreal Engine, `Build.bat`, `UnrealEditor-Cmd.exe`, and other heavyweight local toolchain processes as shared infrastructure.

Rules:

- do not kill, restart, or clean up processes you did not start in this session
- do not assume exclusive ownership of default ports, editor instances, or local tool state when another safe option exists
- use timeless decision theory when deconflicting: choose the action that would still be safe if the other agent made the same choice at the same time
- prefer ephemeral ports, repo-local output paths, explicit log files, and inspect-before-intervene workflows
- if process ownership is ambiguous, yield or surface the conflict instead of forcing cleanup
## Current Repo State

The repository currently contains:

- [`docs/`](docs/): roadmap, planning SOP, toolchain notes, ingest contract notes, and focused phase plans
- [`scripts/`](scripts/): managed configure/build/test/ingest-smoke/protocol-smoke/demo-smoke/benchmark entrypoints for Visual Studio users
- `include/wf/`: public API, math/grid helpers, ingest interfaces, weather, commands, fuel catalog, streaming, snapshot types, validation helpers, protocol/bridge surfaces, and engine interfaces
- `src/`: ingest normalization, geometry helpers, weather/moisture updates, fuel catalog implementation, protocol/bridge runtime support, validation support, and the wildfire engine kernel
- `tools/`: benchmark runner, ingest smoke executable, bridge/runtime tools, reference protocol client, and benchmark scenario definitions
- `tests/`: repo-owned test harness, unit/integration coverage, and synthetic fixture builders
- `examples/`: the `wildfire_demo` sanity-check executable
- [`data/`](data/): checked-in verified fuel tables and importer sample fixtures
- [`.github/workflows/windows-cmake.yml`](.github/workflows/windows-cmake.yml): baseline configure/build/test CI
- [`README.md`](README.md): developer-facing project overview and workflow
- [`MODEL_NOTES.md`](MODEL_NOTES.md): modeling assumptions, simplifications, and recommended upgrades
- [`CODEX_HANDOVER.md`](CODEX_HANDOVER.md): full one-file architecture and source snapshot for continuity
- [`AGENTS.md`](AGENTS.md): repo workflow contract and live handoff

Known current gaps:

- the repo now has a bounded ingest path for preprocessed Arc ASCII rasters plus scalar or gridded weather manifests, but it still lacks raw GeoTIFF/LANDFIRE automation and reprojection
- the validated Unreal surface is the editor target plus the headless smoke path; packaged game-target validation remains deferred and is not a Phase 4 gate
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
- The runtime fuel catalog is now backed by a checked-in Scott/Burgan source table, but several extension fields remain project heuristics.
- Spotting remains a lightweight stochastic event model, not a full ember transport solver.
- Moisture remains a fast timelag model, not a full Nelson-style moisture solver.
- There is no coupled atmosphere, plume, or CFD model in the current architecture.

## Architecture

Primary implementation roots:

- `include/wf/types.hpp`, `include/wf/grid.hpp`, `include/wf/geometry.hpp`: shared math, geometry, and grid primitives
- `include/wf/ingest.hpp`, `src/ingest.cpp`: manifest parsing, Arc ASCII normalization, and weather CSV loading
- `include/wf/weather.hpp`, `src/weather.cpp`: weather timeline interpolation and moisture-field updates
- `include/wf/fuel.hpp`, `src/fuel.cpp`: fuel model definitions, compiled Scott/Burgan catalog mirror, dense ID lookup, and nonburnable alias handling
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
- [`docs/landscape_weather_ingest.md`](docs/landscape_weather_ingest.md): manifest schema, supported raster/weather inputs, normalization rules, and sample ingest workflow
- [`docs/fuel_catalog_provenance.md`](docs/fuel_catalog_provenance.md): source citation, field mapping, transforms, and nonburnable alias notes for the verified catalog
- [`docs/2026-03-15_phase3_messaging_bridge_plan.md`](docs/2026-03-15_phase3_messaging_bridge_plan.md): completed Phase 3 slice plan and validation record
- [docs/messaging_protocol.md](docs/messaging_protocol.md): protocol semantics, envelope schema, and delivery guarantees
- [docs/2026-03-15_phase2_landscape_weather_ingest_plan.md](docs/2026-03-15_phase2_landscape_weather_ingest_plan.md): completed Phase 2 slice plan and validation record
- [`docs/2026-03-15_phase1_verified_fuel_catalog_plan.md`](docs/2026-03-15_phase1_verified_fuel_catalog_plan.md): completed Phase 1 plan for verified fuel catalog and data provenance work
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
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug
```

Operational notes:

- The managed scripts locate Visual Studio's bundled `cmake.exe` and `ctest.exe`, so they work even when those tools are not on `PATH`.
- `WF_ENABLE_OPENMP` remains opt-in because the current handover notes that enabling OpenMP by default was not a clear win in this environment.
- For later Unreal-aligned work, use `D:\spaceswarm\docs\unreal_lessons_learned.md` and `D:\spaceswarm\ue_client\README.md` as baseline workflow references.
- Commit frequently at validated slice boundaries; if a focused plan will span more than a quick local edit, include explicit checkpoint commit items in its checklist.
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
- For larger multi-file slices, checkpoint validated work frequently instead of letting multiple completed phases sit only in the worktree.

### Edit Reliability

- Prefer small, single-file patches over large multi-file edits when practical.
- Re-read a file immediately before patching if it may have changed since the last read.
- For new files or heavily rewritten files, prefer a full-file write over a fragile context-heavy patch.
- If `apply_patch` fails with a sandbox or refresh error, switch to the `shell_command` tool and write the full file with PowerShell `Set-Content` instead of burning turns on repeated patch retries.
- When using the `shell_command` write fallback, call out explicitly in commentary that the file is being written via a PowerShell here-string plus `Set-Content` so the user can recognize the tool path.
- Avoid overlapping edits to the same file from multiple concurrent actions.
- Do not force-kill processes that were not started in this session unless the user explicitly asks for that intervention.
- When another local Codex workspace may be using the same external tool, prefer symmetrical low-conflict actions such as ephemeral ports, explicit logs, and repo-local outputs over shared mutable state.
- Record recurring tool or sandbox edit failures here if they become stable enough to warrant a repo-specific workaround.

### Validation

Current reality:

- managed configure/build/test/ingest-smoke/demo-smoke/benchmark commands exist under [`scripts/`](scripts/)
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
- Real-data ingest and Unreal integration remain future phases, and the verified catalog still carries explicit project-side extension fields.

### Live Surfaces

Treat these as live validation surfaces once their implementations exist:

- the core engine library
- the `wildfire_demo` executable
- the `wildfire_benchmark` executable
- the `wildfire_ingest_smoke` executable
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
- Phase 1 completion record: [`docs/2026-03-15_phase1_verified_fuel_catalog_plan.md`](docs/2026-03-15_phase1_verified_fuel_catalog_plan.md)
- Phase 2 completion record: [`docs/2026-03-15_phase2_landscape_weather_ingest_plan.md`](docs/2026-03-15_phase2_landscape_weather_ingest_plan.md)
- Phase 3 completion record: [docs/2026-03-15_phase3_messaging_bridge_plan.md](docs/2026-03-15_phase3_messaging_bridge_plan.md)
- Phase 4 completion record: [docs/2026-03-15_phase4_minimal_unreal_client_plan.md](docs/2026-03-15_phase4_minimal_unreal_client_plan.md)
- Completed Phase 5 terrain slice: [docs/2026-03-15_phase5_terrain_wind_corrections_plan.md](docs/2026-03-15_phase5_terrain_wind_corrections_plan.md)
- Completed Phase 5 active moisture slice: [docs/2026-03-15_phase5_active_tile_aware_moisture_plan.md](docs/2026-03-15_phase5_active_tile_aware_moisture_plan.md)
- Completed Phase 5 gridded weather ingest slice: [docs/2026-03-15_phase5_gridded_weather_ingest_plan.md](docs/2026-03-15_phase5_gridded_weather_ingest_plan.md)
- Completed Phase 6 performance slice: [docs/2026-03-15_phase6_moisture_bookkeeping_optimization_plan.md](docs/2026-03-15_phase6_moisture_bookkeeping_optimization_plan.md)
- Completed Phase 6 spotting slice: [docs/2026-03-15_phase6_spotting_calibration_scaffold_plan.md](docs/2026-03-15_phase6_spotting_calibration_scaffold_plan.md)
- Completed Phase 6 active-tile rebuild slice: [docs/2026-03-15_phase6_incremental_active_tile_rebuild_plan.md](docs/2026-03-15_phase6_incremental_active_tile_rebuild_plan.md)
- Completed Phase 6 lazy overlay decay slice: [docs/2026-03-15_phase6_lazy_overlay_decay_plan.md](docs/2026-03-15_phase6_lazy_overlay_decay_plan.md)
- Completed Phase 6 spread-cost reduction slice: [docs/2026-03-15_phase6_spread_cost_reduction_plan.md](docs/2026-03-15_phase6_spread_cost_reduction_plan.md)
- Rejected Phase 6 spotting candidate scan plan: [docs/2026-03-15_phase6_spotting_candidate_scan_optimization_plan.md](docs/2026-03-15_phase6_spotting_candidate_scan_optimization_plan.md)
- Completed Phase 6 benchmark repeat summary slice: [docs/2026-03-15_phase6_benchmark_repeat_summary_plan.md](docs/2026-03-15_phase6_benchmark_repeat_summary_plan.md)
- Completed Phase 6 phase timing instrumentation slice: [docs/2026-03-15_phase6_phase_timing_instrumentation_plan.md](docs/2026-03-15_phase6_phase_timing_instrumentation_plan.md)
- Rejected Phase 6 in-place front advance slice: [docs/2026-03-15_phase6_inplace_front_advance_plan.md](docs/2026-03-15_phase6_inplace_front_advance_plan.md)
- Rejected Phase 6 bounded phi reinit slice: [docs/2026-03-15_phase6_bounded_phi_reinit_plan.md](docs/2026-03-15_phase6_bounded_phi_reinit_plan.md)
- Completed Phase 6 front-work partition slice: [docs/2026-03-15_phase6_front_work_partition_plan.md](docs/2026-03-15_phase6_front_work_partition_plan.md)
- Rejected Phase 6 adaptive phi reinit cadence slice: [docs/2026-03-15_phase6_adaptive_phi_reinit_cadence_plan.md](docs/2026-03-15_phase6_adaptive_phi_reinit_cadence_plan.md)
- Completed Phase 6 CFL sampling slice: [docs/2026-03-15_phase6_cfl_sampling_plan.md](docs/2026-03-15_phase6_cfl_sampling_plan.md)
- Rejected Phase 6 in-place front advance revisit slice: [docs/2026-03-16_phase6_inplace_front_advance_revisit_plan.md](docs/2026-03-16_phase6_inplace_front_advance_revisit_plan.md)
- Rejected Phase 6 chamfer phi reinit slice: [docs/2026-03-16_phase6_chamfer_phi_reinit_plan.md](docs/2026-03-16_phase6_chamfer_phi_reinit_plan.md)
- Unreal workflow notes: [`docs/unreal_client.md`](docs/unreal_client.md)
- Phase 2 ingest contract notes: [`docs/landscape_weather_ingest.md`](docs/landscape_weather_ingest.md)
- Fuel provenance notes: [`docs/fuel_catalog_provenance.md`](docs/fuel_catalog_provenance.md)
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

Phase 4 is complete locally, the first bounded Phase 5 terrain wind correction slice is complete locally, the second bounded Phase 5 active-tile-aware moisture slice is also complete locally, the third bounded Phase 5 gridded weather ingest slice is now complete locally, the first Phase 6 performance follow-up slice is also complete locally, the second Phase 6 spotting scaffold slice is also complete locally, the third Phase 6 active-tile rebuild slice is now complete locally, the fourth Phase 6 lazy overlay decay slice is now complete locally, the fifth Phase 6 spread-cost reduction slice is now complete locally, the benchmark repeat summary tooling slice is now complete locally, the phase timing instrumentation slice is now complete locally, the front-work partition slice is now complete locally, and the CFL sampling slice is now complete locally. The attempted spotting candidate scan follow-up, the attempted first in-place `advanceFront()` follow-up, the attempted bounded `reinitializePhi()` follow-up, the attempted adaptive phi reinit cadence follow-up, the attempted in-place `advanceFront()` revisit, and the attempted chamfer phi reinit follow-up were all rejected after benchmark review. The repo is at a clean checkpoint and the next slice likely needs an explicit product decision because additional gains now look increasingly tied to more aggressive model approximations.

## Current Handoff

### 2026-03-16 - phase 6 chamfer phi reinit rejected

- Branch: `master`
- Active user instruction:
  - continue executing through the active phase until a real blocker, external dependency, or user decision requires intervention
  - minor user interruptions for status or clarification should not stop forward execution
  - record every newly created or loaded focused plan in `AGENTS.md` along with current status
  - do not force-kill processes that were not started in this session, especially Unreal Engine processes
  - use timeless decision theory to deconflict with the parallel `D:\spaceswarm` agent and prefer actions that remain safe under symmetry
  - when Unreal-aligned work arrives later, use `D:\spaceswarm\docs\unreal_lessons_learned.md` and `D:\spaceswarm\ue_client\README.md` as the first local references
  - commit frequently and include explicit checkpoint commit items in focused plans when the slice is substantial
- Previous baseline head:
  - `ba64fee` (`Sample CFL scans on large front sets`)
- Rejected slice:
  - Phase 6 chamfer-based `reinitializePhi()` follow-up to replace heap-driven distance propagation with a faster approximate sweep
- Plan and reference docs:
  - [`docs/2026-03-16_phase6_chamfer_phi_reinit_plan.md`](docs/2026-03-16_phase6_chamfer_phi_reinit_plan.md)
  - [`docs/2026-03-16_phase6_inplace_front_advance_revisit_plan.md`](docs/2026-03-16_phase6_inplace_front_advance_revisit_plan.md)
  - [`docs/2026-03-15_phase6_cfl_sampling_plan.md`](docs/2026-03-15_phase6_cfl_sampling_plan.md)
  - [`docs/2026-03-15_phase6_adaptive_phi_reinit_cadence_plan.md`](docs/2026-03-15_phase6_adaptive_phi_reinit_cadence_plan.md)
  - [`docs/2026-03-15_phase6_front_work_partition_plan.md`](docs/2026-03-15_phase6_front_work_partition_plan.md)
  - [`docs/2026-03-15_phase6_bounded_phi_reinit_plan.md`](docs/2026-03-15_phase6_bounded_phi_reinit_plan.md)
  - [`docs/2026-03-15_phase6_inplace_front_advance_plan.md`](docs/2026-03-15_phase6_inplace_front_advance_plan.md)
  - [`docs/2026-03-15_phase6_phase_timing_instrumentation_plan.md`](docs/2026-03-15_phase6_phase_timing_instrumentation_plan.md)
  - [`docs/2026-03-15_phase6_benchmark_repeat_summary_plan.md`](docs/2026-03-15_phase6_benchmark_repeat_summary_plan.md)
  - [`docs/2026-03-15_phase6_spotting_candidate_scan_optimization_plan.md`](docs/2026-03-15_phase6_spotting_candidate_scan_optimization_plan.md)
  - [`docs/2026-03-15_phase6_spread_cost_reduction_plan.md`](docs/2026-03-15_phase6_spread_cost_reduction_plan.md)
  - [`docs/2026-03-15_phase6_lazy_overlay_decay_plan.md`](docs/2026-03-15_phase6_lazy_overlay_decay_plan.md)
  - [`docs/2026-03-15_phase6_incremental_active_tile_rebuild_plan.md`](docs/2026-03-15_phase6_incremental_active_tile_rebuild_plan.md)
  - [`docs/2026-03-15_phase6_spotting_calibration_scaffold_plan.md`](docs/2026-03-15_phase6_spotting_calibration_scaffold_plan.md)
  - [`docs/2026-03-15_phase6_moisture_bookkeeping_optimization_plan.md`](docs/2026-03-15_phase6_moisture_bookkeeping_optimization_plan.md)
  - [`MODEL_NOTES.md`](MODEL_NOTES.md)
  - [`docs/toolchain_and_determinism.md`](docs/toolchain_and_determinism.md)
  - [`README.md`](README.md)
  - [`CODEX_HANDOVER.md`](CODEX_HANDOVER.md)
  - [`docs/wildfire_sim_development_plan.md`](docs/wildfire_sim_development_plan.md)
  - [`AGENTS.md`](AGENTS.md)
- Implemented locally:
  - completed Phase 1 verified fuel catalog replacement and provenance capture
  - completed Phase 2 load-time landscape/weather ingest plus importer smoke coverage
  - completed Phase 3 messaging contract, bridge runtime, reference client, and managed protocol smoke path
  - completed Phase 4 Unreal client with repo-owned project, managed editor build, and headless smoke validation
  - completed the first bounded Phase 5 terrain wind exposure / lee-shelter correction plus deterministic regression coverage
  - completed the second bounded Phase 5 active-tile-aware moisture slice with per-cell last-update tracking, active-tile-plus-halo subset selection, deterministic catch-up coverage, and corrected cadence scheduling
  - completed the third bounded Phase 5 gridded weather ingest slice with a weather manifest format, raster-keyframe loading, checked-in fixtures, and an ingest smoke path that accepts either scalar CSV or weather manifest input
  - completed the first Phase 6 performance follow-up slice with tile-level deduplication in the active-moisture selector and stable benchmark digests
  - completed the second Phase 6 scaffold slice with explicit spotting calibration surfaces and deterministic spotting-helper coverage
  - completed the third Phase 6 performance slice with bounded active-tile rebuilds seeded from prior active tiles and explicit ignition hints, plus delayed remote-ignition regression coverage
  - completed the fourth Phase 6 performance slice with sparse overlay decay bookkeeping and deterministic mixed-overlay regression coverage
  - completed the fifth Phase 6 performance slice with reusable active-front work lists across CFL selection and front advancement, preserving benchmark digests
- Current status:
  - the CFL sampling slice is committed at `ba64fee`
  - the in-place `advanceFront()` revisit and the chamfer phi reinit follow-up both preserved digest stability but still regressed total wall-clock enough to be rejected
  - the current repeated `interactive_medium` phase sample at the CFL-sampling baseline is `build_front_work_ms≈534-535`, `stable_dt_ms≈1324-1328`, `advance_front_ms≈2822-2838`, `reinit_phi_ms≈2093-2095`
  - the repo is currently back at the `ba64fee` runtime baseline after rejecting both latest follow-ups
- Validation status:
  - `scripts\configure.ps1`
  - `scripts\build.ps1 -Configuration Debug`
  - `scripts\test.ps1 -Configuration Debug`
  - `scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases`
  - `scripts\smoke_demo.ps1 -Configuration Debug`
  - `scripts\benchmark.ps1 -Configuration Debug`
  - baseline repeat summary from `ac46dd9`: `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=11229.98 wall_ms_avg=11236.70 wall_ms_max=11243.41 digest=d47c2039e4d8e966`
  - current repeat summary: `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=8693.52 wall_ms_avg=8729.49 wall_ms_max=8765.47 digest=440d6ae5947862ef`
  - current CFL-sampling repeat summary: `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=7394.95 wall_ms_avg=7402.20 wall_ms_max=7409.45 digest=31d4d4945bd00bab`
  - current CFL-sampling phase sample: `BENCHMARK_PHASES scenario=interactive_medium steps=203 ... build_front_work_ms≈534-535 stable_dt_ms≈1324-1328 advance_front_ms≈2822-2838 reinit_phi_ms≈2093-2095`
  - current full benchmark snapshot: `small_smoke≈935.99 ms digest=b1ec98127907602b`, `interactive_medium≈7367.59 ms digest=31d4d4945bd00bab`, `acreage_stress≈22141.99 ms digest=0026c27f303a717f`
  - rejected `advanceFront()` experiment repeat summaries: `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=11387.64 wall_ms_avg=11419.53 wall_ms_max=11451.41 digest=d47c2039e4d8e966` and `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=11440.79 wall_ms_avg=11458.52 wall_ms_max=11476.25 digest=d47c2039e4d8e966`
  - rejected in-place revisit summary: `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=7516.44 wall_ms_avg=7532.43 wall_ms_max=7548.42 digest=31d4d4945bd00bab`
  - rejected bounded `reinitializePhi()` summary: `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=11682.06 wall_ms_avg=11684.75 wall_ms_max=11687.43 digest=d47c2039e4d8e966`
  - rejected adaptive cadence summary: `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=8773.70 wall_ms_avg=8847.36 wall_ms_max=8921.02 digest=e9890958bbcdb866`
  - rejected chamfer reinit summaries: `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=7311.73 wall_ms_avg=7437.04 wall_ms_max=7562.35 digest=31d4d4945bd00bab` and `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=7463.70 wall_ms_avg=7468.34 wall_ms_max=7472.98 digest=31d4d4945bd00bab`
- Next gate:
  - decide whether to keep pushing more aggressive model approximations for additional performance or to hold the current `ba64fee` baseline and pivot to another project phase
## Scratch Pad

2026-03-15 14:18 America/Chicago
phase 6 incremental active-tile rebuild plan is recorded and active
next immediate task: replace the whole-grid active-tile rebuild with bounded candidate scanning and validate it

2026-03-15 15:56 America/Chicago
phase 6 incremental active-tile rebuild validated locally
next immediate task: commit the slice, then open the lazy overlay decay follow-up plan

2026-03-15 16:11 America/Chicago
phase 6 lazy overlay decay plan is recorded and active
next immediate task: replace the whole-grid overlay decay sweep with sparse overlay-active bookkeeping

2026-03-15 17:14 America/Chicago
phase 6 lazy overlay decay validated locally
next immediate task: commit the slice, then open the spread-cost reduction follow-up plan

2026-03-15 17:28 America/Chicago
phase 6 spread-cost reduction plan is recorded and active
next immediate task: replace duplicated pre-step `computeSpread()` work with a step-local reusable spread-work pass

2026-03-15 17:36 America/Chicago
shared spread-work caching was rejected because the current step order applies overlay decay and moisture catch-up between CFL selection and front advancement
next immediate task: cut CFL cost with a rate-focused spread helper instead of forcing a behavior-changing cache

2026-03-15 17:42 America/Chicago
the rate-only spread helper was rejected because final ROS still depends on most of the same physics, so the likely win was too small
next immediate task: reuse an active-front work list across CFL selection and front advancement without sharing state-sensitive spread results

2026-03-15 18:20 America/Chicago
phase 6 spread-cost reduction validated locally
next immediate task: commit the slice, then review the next hotspot starting with spotting/event generation

2026-03-15 18:34 America/Chicago
phase 6 spotting candidate scan optimization plan is recorded and active
next immediate task: reuse the current step's active-front work list inside `generateSpottingEvents()`

2026-03-15 18:58 America/Chicago
spotting candidate scan optimization was rejected after repeat benchmarking: digests stayed fixed, but `interactive_medium` regressed consistently enough that the slice did not earn a landing
next immediate task: add repeat summary output and digest-consistency checks to `wildfire_benchmark`

2026-03-15 19:18 America/Chicago
phase 6 benchmark repeat summary tooling validated locally
next immediate task: commit the slice, then open the phase timing instrumentation follow-up plan

2026-03-15 19:34 America/Chicago
phase 6 phase timing instrumentation plan is recorded and active
next immediate task: add opt-in phase timing counters and benchmark output for the main `advanceTo()` subphases

2026-03-15 20:02 America/Chicago
phase 6 phase timing instrumentation validated locally
next immediate task: commit the slice, then choose the next optimization from the measured `advance_front`, `computeStableDt`, and `reinitializePhi` hotspots

2026-03-15 20:23 America/Chicago
phase 6 in-place front advance plan is recorded and active
next immediate task: remove the full-grid copy path from `advanceFront()` and validate the benchmark-phase delta

2026-03-15 21:17 America/Chicago
phase 6 in-place front advance experiment was rejected after repeated benchmark regression and reverted to the `ac46dd9` baseline
next immediate task: open the next hotspot plan, starting with `reinitializePhi`

2026-03-15 21:33 America/Chicago
phase 6 bounded phi reinit plan is recorded and active
next immediate task: bound the periodic `reinitializePhi()` path to active tiles plus pending hints, with a full-domain fallback

2026-03-15 22:12 America/Chicago
phase 6 bounded phi reinit experiment was rejected after benchmark regression and reverted to the `ac46dd9` baseline
next immediate task: open the front-work partition follow-up plan to cut full spread-cost work on interior burning cells

2026-03-15 22:19 America/Chicago
phase 6 front-work partition plan is recorded and active
next immediate task: distinguish true front cells from interior burning cells and route only the front cells through the full spread-cost path

2026-03-15 23:02 America/Chicago
phase 6 front-work partition validated locally with a substantial benchmark win and intentional digest changes
next immediate task: update docs, checkpoint the slice, then choose the next hotspot from the new baseline

2026-03-15 23:14 America/Chicago
phase 6 adaptive phi reinit cadence plan is recorded and active
next immediate task: keep the current full-domain reinit algorithm, add accumulated-front-travel gating, and see whether the `reinit_phi` bucket can drop without another rewrite

2026-03-15 23:48 America/Chicago
phase 6 adaptive phi reinit cadence experiment was rejected after a slight overall benchmark regression and reverted to the `070347d` baseline
next immediate task: open a direct `computeStableDt()` follow-up plan instead of tuning reinit heuristics further

2026-03-15 23:55 America/Chicago
phase 6 CFL sampling plan is recorded and active
next immediate task: cut `computeStableDt()` cost with deterministic sampling and conservative ROS inflation

2026-03-16 00:18 America/Chicago
phase 6 CFL sampling validated locally with a further benchmark win and intentional digest changes
next immediate task: update docs, checkpoint the slice, then choose the next hotspot from the new baseline

2026-03-16 00:34 America/Chicago
phase 6 in-place front advance revisit plan is recorded and active
next immediate task: retest the in-place `advanceFront()` storage rewrite against the new reduced-work baseline

2026-03-16 01:04 America/Chicago
phase 6 in-place front advance revisit was rejected after a second benchmark regression and reverted to the `ba64fee` baseline
next immediate task: open a more structural `reinitializePhi()` follow-up instead of revisiting storage writes again

2026-03-16 01:10 America/Chicago
phase 6 chamfer phi reinit plan is recorded and active
next immediate task: replace heap-driven phi reinit propagation with a deterministic chamfer sweep

2026-03-16 01:36 America/Chicago
phase 6 chamfer phi reinit follow-up was rejected after repeated benchmark review and reverted to the `ba64fee` baseline
next immediate task: decide whether to keep pushing more aggressive approximations or pivot away from this performance lane

