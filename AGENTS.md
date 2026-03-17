# Wildfire Simulation Agent Guide

`AGENTS.md` is the canonical agent document for this repo.

- Keep stable repo guidance here.
- Keep the most recent checkpoint in [`## Current Handoff`](#current-handoff).
- When architecture, workflow, validation expectations, or planning conventions change, update this file in the same slice.

## Project Overview

`wildfiresim` is a realtime wildfire spread engine built around a tiled raster landscape, active-band signed-distance front tracking, suppression overlays, and transport-agnostic frame streaming.

- Status: Phase 0 engineering guardrails, the Phase 1 verified fuel catalog, the Phase 2 landscape/weather ingest slice, the Phase 2 vegetation-scenario package builder follow-up, the Phase 2 optional raw-GeoTIFF ingest follow-up, the Phase 2 raw-weather GeoTIFF preprocessing follow-up, the Phase 2 broader raster-weather operational adapter follow-up, the Phase 2 GRIB weather metadata adapter follow-up, the Phase 2 GFS NOMADS weather download follow-up, the Phase 2 GFS NOMADS cycle-discovery follow-up, the Phase 2 HRRR NOMADS weather adapter follow-up, the Phase 2 provider-specific LANDFIRE landscape adapter follow-up, the Phase 2 LANDFIRE bundle autodiscovery follow-up, the Phase 2 LFPS remote download automation follow-up, the Phase 2 LFPS operational hardening follow-up, the Phase 3 messaging/bridge slice, the Phase 4 minimal Unreal client slice, and the accepted Phase 5/6 runtime upgrades are now in place alongside the working engine and demo; the repo has managed scripts, CTest coverage, synthetic fixtures, a benchmark runner, baseline CI, a checked-in Scott/Burgan source table with provenance notes, a bounded Arc ASCII/CSV ingest path, checked-in aligned, raw-raster, raw-weather, broader raster-weather, GRIB weather, GFS/NOMADS weather, HRRR/NOMADS weather, LANDFIRE-style, and LFPS-style fixtures plus a LANDFIRE bundle archive, an offline vegetation-package builder, optional rasterio-backed landscape GeoTIFF plus generalized weather-raster, GRIB-metadata, GFS/NOMADS download plus latest-cycle-discovery, and HRRR/NOMADS preprocessing stages, provider-specific LANDFIRE adapters on top of that seam including an operationally hardened LFPS downloader with catalog resolution, run metadata, and archive reuse, a versioned JSON-line bridge protocol, a validated reference client, a repo-owned Unreal 5.7 demo client with managed editor-build and smoke workflows, and bounded terrain/moisture/performance follow-ups in the core spread path
- Primary goal: preserve realtime interaction on consumer hardware while upgrading scientific fidelity, validation quality, and downstream integration surfaces
- Core areas: spread kernel, fuel/moisture modeling, suppression and ignition command ingestion, snapshot/frame export, validation/benchmark tooling, and future transport or Unreal integration
- Canonical design constraints currently come from [`docs/reference/CODEX_HANDOVER.md`](docs/reference/CODEX_HANDOVER.md), [`docs/reference/MODEL_NOTES.md`](docs/reference/MODEL_NOTES.md), and the roadmap under [`docs/`](docs/)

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

- [`docs/`](docs/): onboarding guides, stable reference docs, roadmap/process notes, active plans, and archived history
- [`scripts/`](scripts/): managed configure/build/test/prepare-landscape/install-gis-deps/prepare-landscape-geotiff/prepare-weather-geotiff/prepare-weather-raster/prepare-weather-grib/prepare-weather-gfs-nomads/prepare-weather-hrrr-nomads/prepare-landscape-landfire/prepare-landscape-landfire-bundle/prepare-landscape-landfire-lfps/ingest-smoke/protocol-smoke/demo-smoke/benchmark entrypoints for Visual Studio users
- `include/wf/`: public API, math/grid helpers, ingest interfaces, weather, commands, fuel catalog, streaming, snapshot types, validation helpers, protocol/bridge surfaces, and engine interfaces
- `src/`: ingest normalization, geometry helpers, weather/moisture updates, fuel catalog implementation, protocol/bridge runtime support, validation support, and the wildfire engine kernel
- `tools/`: benchmark runner, ingest smoke executable, landscape-prep tools, the raw landscape GeoTIFF, raw weather GeoTIFF compatibility, generalized raster-weather, GRIB weather metadata, GFS/NOMADS weather download, HRRR/NOMADS weather download, explicit LANDFIRE, LANDFIRE bundle, and LFPS preparation tools, bridge/runtime tools, reference protocol client, and benchmark scenario definitions
- `tests/`: repo-owned test harness, unit/integration coverage, and synthetic fixture builders
- `examples/`: the `wildfire_demo` sanity-check executable
- [`data/`](data/): checked-in verified fuel tables plus aligned-raster, raw-GeoTIFF, raw-weather GeoTIFF, broader raster-weather, GRIB weather, GFS/NOMADS weather, HRRR/NOMADS weather, LANDFIRE-style importer sample fixtures, an LFPS-style sample fixture, and a LANDFIRE bundle archive fixture
- [`.github/workflows/windows-cmake.yml`](.github/workflows/windows-cmake.yml): baseline configure/build/test CI
- [`README.md`](README.md): user-facing repo front page and primary entrypoint
- top-level module directories now carry paired user-facing `README.md` and developer-facing `README.dev.md` entrypoints
- [`docs/reference/MODEL_NOTES.md`](docs/reference/MODEL_NOTES.md): modeling assumptions, simplifications, and recommended upgrades
- [`docs/reference/CODEX_HANDOVER.md`](docs/reference/CODEX_HANDOVER.md): full one-file architecture and source snapshot for continuity
- [`AGENTS.md`](AGENTS.md): repo workflow contract and live handoff

Known current gaps:

- the repo now has bounded aligned-raster, raw-GeoTIFF, raw-weather GeoTIFF compatibility, broader raster-weather, local GRIB metadata autodiscovery, GFS/NOMADS weather download plus latest-cycle discovery automation, HRRR/NOMADS provider coverage, explicit LANDFIRE, LANDFIRE bundle, and hardened LFPS ingest preparation paths, but it still lacks broader weather-provider coverage beyond GFS and HRRR and live LFPS end-to-end smoke that uses a user-owned email address plus the external job queue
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
- `include/wf/ingest.hpp`, `src/ingest.cpp`: manifest parsing, Arc ASCII normalization, and weather-path loading
- `include/wf/scenario_prep.hpp`, `src/scenario_prep.cpp`: offline vegetation-source mapping and landscape-package emission
- `tools/prepare_landscape_geotiff.py`, `scripts/install_gis_deps.ps1`, `scripts/prepare_landscape_geotiff.ps1`: optional rasterio-backed raw-GeoTIFF reprojection/alignment workflow
- `tools/prepare_weather_hrrr_nomads.py`, `tools/prepare_weather_gfs_nomads.py`, `tools/prepare_weather_grib.py`, `tools/prepare_weather_raster.py`, `tools/prepare_weather_geotiff.py`, `scripts/prepare_weather_hrrr_nomads.ps1`, `scripts/prepare_weather_gfs_nomads.ps1`, `scripts/prepare_weather_grib.ps1`, `scripts/prepare_weather_raster.ps1`, `scripts/prepare_weather_geotiff.ps1`: optional rasterio-backed weather preprocessing into the runtime weather-manifest seam through the original GeoTIFF contract, the broader raster-weather selector contract, a bounded GRIB metadata adapter, and live-capable GFS/NOMADS plus HRRR/NOMADS download adapters with latest-available cycle discovery
- `tools/prepare_landscape_landfire.py`, `scripts/prepare_landscape_landfire.ps1`: provider-specific LANDFIRE adapter that auto-generates the generic GeoTIFF manifest and identity fuel mapping for direct fuel-model rasters
- `tools/prepare_landscape_landfire_bundle.py`, `scripts/prepare_landscape_landfire_bundle.ps1`: bounded local bundle extraction plus filename autodiscovery that emits the existing LANDFIRE source manifest seam
- `tools/prepare_landscape_landfire_lfps.py`, `scripts/prepare_landscape_landfire_lfps.ps1`: operationally hardened LFPS downloader/preparation workflow with catalog-backed layer resolution, persisted run metadata, resume/reuse controls, and archive replay into the existing LANDFIRE source manifest seam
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

- [`docs/reference/CODEX_HANDOVER.md`](docs/reference/CODEX_HANDOVER.md): authoritative one-file handoff, architecture summary, next-step roadmap, and current source snapshot
- [`docs/reference/MODEL_NOTES.md`](docs/reference/MODEL_NOTES.md): modeling assumptions, included features, simplifications, and recommended upgrades
- [`docs/roadmap/wildfire_sim_development_plan.md`](docs/roadmap/wildfire_sim_development_plan.md): canonical repo-level roadmap from the current engine baseline to a validated realtime closed loop
- [`docs/guides/first_time_setup.md`](docs/guides/first_time_setup.md): detailed first-time setup, onboarding, and validated end-to-end bring-up path
- [`docs/reference/landscape_weather_ingest.md`](docs/reference/landscape_weather_ingest.md): manifest schema, supported raster/weather inputs, normalization rules, and sample ingest workflow
- [`docs/reference/fuel_catalog_provenance.md`](docs/reference/fuel_catalog_provenance.md): source citation, field mapping, transforms, and nonburnable alias notes for the verified catalog
- [`docs/reference/messaging_protocol.md`](docs/reference/messaging_protocol.md): protocol semantics, envelope schema, and delivery guarantees
- [`docs/reference/project_snapshot.md`](docs/reference/project_snapshot.md): preserved detailed repo status, validation surface, and module snapshot that no longer belongs on the front page
- [`docs/reference/toolchain_and_determinism.md`](docs/reference/toolchain_and_determinism.md): MSVC/CMake workflow, compile defaults, and benchmark snapshot
- [`docs/process/planning_sop.md`](docs/process/planning_sop.md): repo standard for roadmap and focused slice plans
- [`docs/plans/README.md`](docs/plans/README.md): active in-progress slice plans
- [`docs/.archive/`](docs/.archive/): completed and superseded dated slice history
- [`README.md`](README.md): user-facing repo front page and docs entrypoint

When in doubt, prefer the handover for architecture semantics, `docs/reference/MODEL_NOTES.md` for scientific caveats, `docs/roadmap/wildfire_sim_development_plan.md` for sequencing and milestone intent, `docs/reference/toolchain_and_determinism.md` for workflow and baseline measurements, and `docs/process/planning_sop.md` for planning shape.

## Ops Notes

Useful current commands:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_geotiff.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_geotiff.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_raster.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_grib.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_bundle.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug
```

Validated WSL command shape:

```bash
"/mnt/c/Program Files/PowerShell/7/pwsh.exe" -NoLogo -NoProfile -ExecutionPolicy Bypass -File scripts/configure.ps1
"/mnt/c/Program Files/PowerShell/7/pwsh.exe" -NoLogo -NoProfile -ExecutionPolicy Bypass -File scripts/build.ps1 -Configuration Debug
"/mnt/c/Program Files/PowerShell/7/pwsh.exe" -NoLogo -NoProfile -ExecutionPolicy Bypass -File scripts/test.ps1 -Configuration Debug
```

Operational notes:

- The managed scripts locate Visual Studio's bundled `cmake.exe` and `ctest.exe`, so they work even when those tools are not on `PATH`.
- WSL is a validated editing surface for this repo at `/mnt/e/wildfiresim`; native `rg`, `git`, `python3`, and `apply_patch` work there.
- From WSL, continue to run the managed Windows-first workflows through `"/mnt/c/Program Files/PowerShell/7/pwsh.exe"` so the existing Visual Studio discovery and preset flow stay canonical.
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
- Update [`README.md`](README.md) when the repo front page, primary onboarding entrypoint, or top-level project layout changes.
- Update a top-level module's `README.md` and `README.dev.md` when that module's role, entrypoints, or maintenance expectations materially change.
- Update [`docs/reference/MODEL_NOTES.md`](docs/reference/MODEL_NOTES.md) when modeling assumptions, simplifications, calibration status, or next-upgrade guidance change.
- Update [`docs/reference/CODEX_HANDOVER.md`](docs/reference/CODEX_HANDOVER.md) when architecture contracts, public engine surfaces, or the high-level roadmap materially drift from the current snapshot.
- Update [`docs/roadmap/wildfire_sim_development_plan.md`](docs/roadmap/wildfire_sim_development_plan.md) when phase ordering, milestone scope, or the closed-loop target changes.
- Update [`docs/reference/toolchain_and_determinism.md`](docs/reference/toolchain_and_determinism.md) when build/runtime conventions or benchmark baselines materially change.
- Update [`docs/process/planning_sop.md`](docs/process/planning_sop.md) if the repo's planning process changes.
- Record temporary breakages or known limitations if they cannot be fixed immediately.
- For release-readiness review findings that are concrete enough to drive the next slice, record them in a focused doc under [`docs/plans/`](docs/plans/) while active, then archive them under [`docs/.archive/`](docs/.archive/) when they become historical context.

### Planning

For non-trivial features, create or update a plan doc under [`docs/`](docs/).

Use this rule:

- If the work changes the global roadmap, update [`docs/roadmap/wildfire_sim_development_plan.md`](docs/roadmap/wildfire_sim_development_plan.md).
- If the work is a narrower slice, create a focused plan such as `docs/plans/YYYY-MM-DD_<slice>_plan.md`.
- When creating a focused plan doc, add it to both `## Current Workstream` and `## Current Handoff` in the same edit so it remains discoverable after compaction.
- When a focused plan becomes completed, rejected, or superseded, move it to [`docs/.archive/`](docs/.archive/) and refresh any active references that still point at it.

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

## Current Workstream (2026-03-17)

For continuity on the current repo state, start from:

- Architecture baseline: [`docs/reference/CODEX_HANDOVER.md`](docs/reference/CODEX_HANDOVER.md)
- Modeling baseline: [`docs/reference/MODEL_NOTES.md`](docs/reference/MODEL_NOTES.md)
- Master roadmap: [`docs/roadmap/wildfire_sim_development_plan.md`](docs/roadmap/wildfire_sim_development_plan.md)
- Toolchain baseline: [`docs/reference/toolchain_and_determinism.md`](docs/reference/toolchain_and_determinism.md)
- First-time setup: [`docs/guides/first_time_setup.md`](docs/guides/first_time_setup.md)
- Planning workflow: [`docs/process/planning_sop.md`](docs/process/planning_sop.md)
- Active focused plans: [`docs/plans/README.md`](docs/plans/README.md)
- Current README refresh slice: [`docs/plans/2026-03-17_readme_frontpage_refresh_plan.md`](docs/plans/2026-03-17_readme_frontpage_refresh_plan.md)
- Archived slice history: [`docs/.archive/`](docs/.archive/)
- Canonical repo contract: [`AGENTS.md`](AGENTS.md)

Current major open buckets:

- broader weather-provider coverage beyond the current GFS and HRRR seams
- optional live LFPS submit/poll/download smoke with a user-owned email and the external queue
- packaged Unreal validation beyond the editor-target and headless smoke surface
- planning and ensemble backends after the realtime loop is considered stable enough
- deferred calibration, historical validation, and broader fire-physics maturity work

## Current Handoff

### 2026-03-17 - repo docs reorganized and archived

- Branch: `master`
- Active user instruction:
  - clean up the repo layout
  - move non-root docs out of the root
  - move completed plans and older dated docs into `docs/.archive/`
  - keep remaining docs under purpose-specific folders inside `docs/`
- Base head before this slice:
  - `4177346` (`Refresh MIT license handoff`)
- Landed slice:
  - moved root architecture/model notes into [`docs/reference/`](docs/reference/)
  - split active docs into [`docs/guides/`](docs/guides/), [`docs/reference/`](docs/reference/), [`docs/roadmap/`](docs/roadmap/), [`docs/process/`](docs/process/), and [`docs/plans/`](docs/plans/)
  - moved completed plans and older dated records into [`docs/.archive/`](docs/.archive/)
  - updated repo navigation, planning guidance, and module docs to use the new structure
  - added an archive ignore rule while keeping archived tracked history in git
- Plan and reference docs:
  - [`docs/.archive/2026-03-17_repo_docs_cleanup_plan.md`](docs/.archive/2026-03-17_repo_docs_cleanup_plan.md)
  - [`docs/README.md`](docs/README.md)
  - [`docs/process/planning_sop.md`](docs/process/planning_sop.md)
  - [`docs/reference/CODEX_HANDOVER.md`](docs/reference/CODEX_HANDOVER.md)
  - [`README.md`](README.md)
  - [`AGENTS.md`](AGENTS.md)
- Current status:
  - docs restructure landed in `c98da54` (`Reorganize docs and archive completed plans`)
  - the current handoff refresh sits on top of that restructure and treats the new docs layout as canonical
  - the repo root now keeps only root-level docs and release files; detailed architecture and model notes live under `docs/reference/`
  - active plan creation now routes through `docs/plans/`, and completed or superseded dated docs belong under `docs/.archive/`
  - `docs/.archive/` is gitignored for new archive-only scratch/history files, so intentional archival should happen by moving tracked docs there
- Validation status:
  - docs-only slice; no runtime or build logic changed
  - `git diff --check`: passed before the commit
- Next gate:
  - none for this slice; the repo is in the new docs layout and ready for the next task

## Scratch Pad

2026-03-17 19:28 CDT
Docs reorganization landed in `c98da54`; this handoff now treats the new docs layout as the canonical repo contract

