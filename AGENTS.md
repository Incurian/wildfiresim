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
- [`scripts/`](scripts/): managed configure/build/test/prepare-landscape/install-gis-deps/prepare-landscape-geotiff/prepare-weather-geotiff/prepare-weather-raster/prepare-weather-grib/prepare-weather-gfs-nomads/prepare-weather-hrrr-nomads/prepare-landscape-landfire/prepare-landscape-landfire-bundle/prepare-landscape-landfire-lfps/ingest-smoke/protocol-smoke/demo-smoke/benchmark entrypoints for Visual Studio users
- `include/wf/`: public API, math/grid helpers, ingest interfaces, weather, commands, fuel catalog, streaming, snapshot types, validation helpers, protocol/bridge surfaces, and engine interfaces
- `src/`: ingest normalization, geometry helpers, weather/moisture updates, fuel catalog implementation, protocol/bridge runtime support, validation support, and the wildfire engine kernel
- `tools/`: benchmark runner, ingest smoke executable, landscape-prep tools, the raw landscape GeoTIFF, raw weather GeoTIFF compatibility, generalized raster-weather, GRIB weather metadata, GFS/NOMADS weather download, HRRR/NOMADS weather download, explicit LANDFIRE, LANDFIRE bundle, and LFPS preparation tools, bridge/runtime tools, reference protocol client, and benchmark scenario definitions
- `tests/`: repo-owned test harness, unit/integration coverage, and synthetic fixture builders
- `examples/`: the `wildfire_demo` sanity-check executable
- [`data/`](data/): checked-in verified fuel tables plus aligned-raster, raw-GeoTIFF, raw-weather GeoTIFF, broader raster-weather, GRIB weather, GFS/NOMADS weather, HRRR/NOMADS weather, LANDFIRE-style importer sample fixtures, an LFPS-style sample fixture, and a LANDFIRE bundle archive fixture
- [`.github/workflows/windows-cmake.yml`](.github/workflows/windows-cmake.yml): baseline configure/build/test CI
- [`README.md`](README.md): developer-facing project overview and workflow
- top-level module directories now carry paired user-facing `README.md` and developer-facing `README.dev.md` entrypoints
- [`MODEL_NOTES.md`](MODEL_NOTES.md): modeling assumptions, simplifications, and recommended upgrades
- [`CODEX_HANDOVER.md`](CODEX_HANDOVER.md): full one-file architecture and source snapshot for continuity
- [`AGENTS.md`](AGENTS.md): repo workflow contract and live handoff

Known current gaps:

- the repo now has bounded aligned-raster, raw-GeoTIFF, raw-weather GeoTIFF compatibility, broader raster-weather, local GRIB metadata autodiscovery, GFS/NOMADS weather download plus latest-cycle discovery automation, HRRR/NOMADS provider coverage, explicit LANDFIRE, LANDFIRE bundle, and hardened LFPS ingest preparation paths, but it still lacks broader weather-provider coverage beyond GFS and HRRR and live LFPS end-to-end smoke that uses a user-owned email address plus the external job queue
- the validated Unreal surface is the editor target plus the headless smoke path; packaged game-target validation remains deferred and is not a Phase 4 gate
- historical calibration and case-study regression work have not started yet
- the March 16, 2026 release-readiness review also recorded four near-term cleanup items before a `v1` tag call: clear queued commands during engine reinitialization, stop replaying old `applied_commands` through `buildFrameDelta()`, reclaim disconnected bridge sessions before runtime shutdown, and fast-forward idle time when only future scheduled commands remain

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
- Update [`README.md`](README.md) when the developer workflow or project layout changes.
- Update a top-level module's `README.md` and `README.dev.md` when that module's role, entrypoints, or maintenance expectations materially change.
- Update [`MODEL_NOTES.md`](MODEL_NOTES.md) when modeling assumptions, simplifications, calibration status, or next-upgrade guidance change.
- Update [`CODEX_HANDOVER.md`](CODEX_HANDOVER.md) when architecture contracts, public engine surfaces, or the high-level roadmap materially drift from the current snapshot.
- Update [`docs/wildfire_sim_development_plan.md`](docs/wildfire_sim_development_plan.md) when phase ordering, milestone scope, or the closed-loop target changes.
- Update [`docs/toolchain_and_determinism.md`](docs/toolchain_and_determinism.md) when build/runtime conventions or benchmark baselines materially change.
- Update [`docs/planning_sop.md`](docs/planning_sop.md) if the repo's planning process changes.
- Record temporary breakages or known limitations if they cannot be fixed immediately.
- For release-readiness review findings that are concrete enough to drive the next slice, record them in a focused doc under [`docs/`](docs/) and mirror the resulting blocker list in `## Current Handoff`.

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
- Validated Phase 2 vegetation scenario package builder plan: [`docs/2026-03-16_phase2_vegetation_scenario_package_builder_plan.md`](docs/2026-03-16_phase2_vegetation_scenario_package_builder_plan.md)
- Validated Phase 2 GeoTIFF ingest via rasterio plan: [`docs/2026-03-16_phase2_geotiff_ingest_rasterio_plan.md`](docs/2026-03-16_phase2_geotiff_ingest_rasterio_plan.md)
- Validated Phase 2 raw weather GeoTIFF preprocessing plan: [`docs/2026-03-16_phase2_weather_geotiff_preprocessing_plan.md`](docs/2026-03-16_phase2_weather_geotiff_preprocessing_plan.md)
- Validated Phase 2 LANDFIRE landscape adapter plan: [`docs/2026-03-16_phase2_landfire_landscape_adapter_plan.md`](docs/2026-03-16_phase2_landfire_landscape_adapter_plan.md)
- Validated Phase 2 LANDFIRE bundle autodiscovery plan: [`docs/2026-03-16_phase2_landfire_bundle_autodiscovery_plan.md`](docs/2026-03-16_phase2_landfire_bundle_autodiscovery_plan.md)
- Validated Phase 2 LFPS remote download automation plan: [`docs/2026-03-16_phase2_landfire_lfps_remote_download_plan.md`](docs/2026-03-16_phase2_landfire_lfps_remote_download_plan.md)
- Validated Phase 2 LFPS operational hardening plan: [`docs/2026-03-16_phase2_lfps_operational_hardening_plan.md`](docs/2026-03-16_phase2_lfps_operational_hardening_plan.md)
- Validated Phase 2 weather raster operational adapter plan: [`docs/2026-03-16_phase2_weather_raster_operational_adapter_plan.md`](docs/2026-03-16_phase2_weather_raster_operational_adapter_plan.md)
- Validated Phase 2 GRIB weather metadata adapter plan: [`docs/2026-03-16_phase2_grib_weather_metadata_adapter_plan.md`](docs/2026-03-16_phase2_grib_weather_metadata_adapter_plan.md)
- Validated Phase 2 GFS NOMADS weather download plan: [`docs/2026-03-16_phase2_weather_gfs_nomads_download_plan.md`](docs/2026-03-16_phase2_weather_gfs_nomads_download_plan.md)
- Validated Phase 2 GFS NOMADS cycle discovery plan: [`docs/2026-03-16_phase2_weather_gfs_nomads_cycle_discovery_plan.md`](docs/2026-03-16_phase2_weather_gfs_nomads_cycle_discovery_plan.md)
- Validated Phase 2 HRRR NOMADS weather adapter plan: [`docs/2026-03-16_phase2_weather_hrrr_nomads_adapter_plan.md`](docs/2026-03-16_phase2_weather_hrrr_nomads_adapter_plan.md)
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
- Module readmes documentation slice: [`docs/2026-03-16_module_readmes_plan.md`](docs/2026-03-16_module_readmes_plan.md)
- Release-readiness review: [`docs/2026-03-16_release_readiness_review.md`](docs/2026-03-16_release_readiness_review.md)
- Completed Phase 0 baseline: [`docs/2026-03-15_phase0_engineering_guardrails_plan.md`](docs/2026-03-15_phase0_engineering_guardrails_plan.md)
- Planning workflow: [`docs/planning_sop.md`](docs/planning_sop.md)
- Canonical repo contract: [`AGENTS.md`](AGENTS.md)

The current roadmap still breaks down into these major phases:

- engineering guardrails and performance harness
- verified fuel catalog and data provenance
- landscape and weather ingest pipeline
- messaging contract, bridge runtime, and reference client
- minimal Unreal demo client
- performance scaling and operational hardening
- optional planning and ensemble backends after the realtime path is trustworthy
- deferred fire-physics improvements, calibration, and validation

Phase 4 is complete locally, the first bounded Phase 5 terrain wind correction slice is complete locally, the second bounded Phase 5 active-tile-aware moisture slice is also complete locally, the third bounded Phase 5 gridded weather ingest slice is now complete locally, the first Phase 6 performance follow-up slice is also complete locally, the second Phase 6 spotting scaffold slice is also complete locally, the third Phase 6 active-tile rebuild slice is now complete locally, the fourth Phase 6 lazy overlay decay slice is now complete locally, the fifth Phase 6 spread-cost reduction slice is now complete locally, the benchmark repeat summary tooling slice is now complete locally, the phase timing instrumentation slice is now complete locally, the front-work partition slice is now complete locally, and the CFL sampling slice is now complete locally. The Phase 2 vegetation scenario package builder follow-up is validated locally with a managed script, fixture-backed tests, and an emitted package that reproduces the direct-ingest fixture smoke digest. The Phase 2 raw-GeoTIFF ingest follow-up is also validated locally with an optional rasterio dependency, a managed preparation script, a checked-in raw fixture, and an emitted package that reproduces that same direct-ingest smoke digest after reprojection/alignment. The Phase 2 raw-weather GeoTIFF preprocessing follow-up is now validated locally with a managed preparation script, a checked-in raw-weather fixture, and an emitted weather manifest that reproduces the checked-in gridded-weather ingest smoke digest after reprojection/alignment. The Phase 2 broader raster-weather operational adapter follow-up is now also validated locally with a managed preparation script, a checked-in NetCDF fixture, a generalized raster-weather tool with explicit path/subdataset/band selectors, and digest-matched weather-manifest emission through both the compatibility GeoTIFF path and the new selector-driven path. The Phase 2 GRIB weather metadata adapter follow-up is now also validated locally with a managed preparation script, a checked-in GFS GRIB subset fixture, a generated raster-weather source manifest, automatic `gdal_data` discovery from the rasterio install, and digest-matched reruns through that generated manifest. The Phase 2 GFS NOMADS weather download follow-up is now also validated locally with a managed preparation script, a checked-in NOMADS source manifest, deterministic fixture-backed GRIB reuse, live historical NOMADS downloads against the same exact March 12, 2026 cycle, and digest-matched weather-manifest emission through both the fixture-backed and live paths. The Phase 2 GFS NOMADS cycle-discovery follow-up is now also validated locally with a latest-cycle selector, deterministic local listing fixtures, official listing-backed live discovery, and digest-matched weather-manifest emission through both the fixture-backed and live latest-cycle paths. The Phase 2 HRRR NOMADS weather adapter follow-up is now also validated locally with a managed preparation script, a checked-in HRRR GRIB subset, deterministic local listing fixtures, and digest-matched weather-manifest emission through explicit-cycle, fixture-backed latest-cycle, and live latest-cycle paths. The Phase 2 LANDFIRE landscape adapter follow-up is now validated locally with a managed preparation script, a checked-in direct-fuel sample fixture, and an emitted package that reproduces that same direct-ingest smoke digest after identity mapping plus GeoTIFF preprocessing. The Phase 2 LANDFIRE bundle autodiscovery follow-up is now validated locally with a managed preparation script, a checked-in zip bundle fixture, and an emitted package that reproduces that same direct-ingest smoke digest after zip extraction, filename autodiscovery, and reuse of the existing LANDFIRE preparation seam. The Phase 2 LFPS remote download automation follow-up is now validated locally with a managed preparation script, a checked-in LFPS-style multiband archive fixture, a live LFPS `healthCheck` probe from WSL, and an emitted package that reproduces that same direct-ingest smoke digest after archive replay, multiband split, slope-component regeneration, and reuse of the existing LANDFIRE preparation seam. The Phase 2 LFPS operational hardening follow-up is now also validated locally with request retry/backoff controls, persisted `lfps_run.json` metadata, resume/reuse controls, a checked-in products catalog fixture, an alias-resolution LFPS source manifest, a live LFPS `products` reachability probe from WSL, and digest-matched package emission through both explicit-code and catalog-resolved archive-backed paths. The roadmap now explicitly defers any additional fire-physics work until after the remaining data, integration, performance, and optional planning features, with calibration and historical validation last within that deferred model-improvement bucket.

## Current Handoff

### 2026-03-16 - release readiness review recorded locally

- Branch: `master`
- Active user instruction:
  - continue executing until the project is complete or a real blocker requires user intervention
  - minor user interruptions for status or clarification should not stop forward execution
  - record every newly created or loaded focused plan in `AGENTS.md` along with current status
  - do not force-kill processes that were not started in this session, especially Unreal Engine processes
  - use timeless decision theory to deconflict with the parallel `D:\spaceswarm` agent and prefer actions that remain safe under symmetry
  - when Unreal-aligned work arrives later, use `D:\spaceswarm\docs\unreal_lessons_learned.md` and `D:\spaceswarm\ue_client\README.md` as the first local references
  - commit frequently and include explicit checkpoint commit items in focused plans when the slice is substantial
- Base head before this slice:
  - `6796629` (`Add module-level user and developer readmes`)
- Landed slice:
  - recorded a full release-readiness review and a concrete four-item cleanup list before any `v1` tag decision
- Plan and reference docs:
  - [`docs/2026-03-16_release_readiness_review.md`](docs/2026-03-16_release_readiness_review.md)
  - [`docs/2026-03-16_module_readmes_plan.md`](docs/2026-03-16_module_readmes_plan.md)
  - [`docs/2026-03-16_phase2_weather_hrrr_nomads_adapter_plan.md`](docs/2026-03-16_phase2_weather_hrrr_nomads_adapter_plan.md)
  - [`docs/2026-03-16_phase2_weather_gfs_nomads_cycle_discovery_plan.md`](docs/2026-03-16_phase2_weather_gfs_nomads_cycle_discovery_plan.md)
  - [`docs/2026-03-16_phase2_weather_gfs_nomads_download_plan.md`](docs/2026-03-16_phase2_weather_gfs_nomads_download_plan.md)
  - [`docs/2026-03-16_phase2_grib_weather_metadata_adapter_plan.md`](docs/2026-03-16_phase2_grib_weather_metadata_adapter_plan.md)
  - [`docs/2026-03-16_phase2_weather_raster_operational_adapter_plan.md`](docs/2026-03-16_phase2_weather_raster_operational_adapter_plan.md)
  - [`docs/2026-03-16_phase2_lfps_operational_hardening_plan.md`](docs/2026-03-16_phase2_lfps_operational_hardening_plan.md)
  - [`docs/2026-03-16_phase2_landfire_lfps_remote_download_plan.md`](docs/2026-03-16_phase2_landfire_lfps_remote_download_plan.md)
  - [`docs/2026-03-16_phase2_landfire_bundle_autodiscovery_plan.md`](docs/2026-03-16_phase2_landfire_bundle_autodiscovery_plan.md)
  - [`docs/2026-03-16_phase2_weather_geotiff_preprocessing_plan.md`](docs/2026-03-16_phase2_weather_geotiff_preprocessing_plan.md)
  - [`docs/2026-03-16_phase2_landfire_landscape_adapter_plan.md`](docs/2026-03-16_phase2_landfire_landscape_adapter_plan.md)
  - [`docs/2026-03-16_phase2_geotiff_ingest_rasterio_plan.md`](docs/2026-03-16_phase2_geotiff_ingest_rasterio_plan.md)
  - [`docs/2026-03-16_phase2_vegetation_scenario_package_builder_plan.md`](docs/2026-03-16_phase2_vegetation_scenario_package_builder_plan.md)
  - [`docs/landscape_weather_ingest.md`](docs/landscape_weather_ingest.md)
  - [`README.md`](README.md)
  - [`MODEL_NOTES.md`](MODEL_NOTES.md)
  - [`CODEX_HANDOVER.md`](CODEX_HANDOVER.md)
  - [`docs/wildfire_sim_development_plan.md`](docs/wildfire_sim_development_plan.md)
  - [`docs/toolchain_and_determinism.md`](docs/toolchain_and_determinism.md)
  - [`AGENTS.md`](AGENTS.md)
- Implemented locally before and including this slice:
  - completed Phase 1 verified fuel catalog replacement and provenance capture
  - completed Phase 2 load-time landscape/weather ingest plus importer smoke coverage
  - completed the Phase 2 vegetation scenario package builder follow-up with a new source-manifest format, explicit vegetation-to-fuel mapping CSV, offline package-emission tooling, managed script wrappers, and fixture-backed regression coverage
  - completed the Phase 2 raw-GeoTIFF follow-up with optional GIS dependency pinning, a repo-owned rasterio preparation tool, managed preparation scripts, and a checked-in raw-raster fixture
  - completed the Phase 2 raw-weather GeoTIFF follow-up with a repo-owned rasterio preparation tool, managed preparation script, checked-in raw-weather fixture, and digest-matched runtime weather-manifest emission
  - completed the Phase 2 broader raster-weather operational adapter follow-up with a generalized rasterio preparation tool, managed preparation script, checked-in NetCDF fixture, and digest-matched runtime weather-manifest emission through explicit path/subdataset/band selectors
  - completed the Phase 2 GRIB weather metadata adapter follow-up with a local metadata-expander, managed preparation script, checked-in GFS subset fixture, generated raster-weather source manifest emission, and digest-matched reruns through the emitted raster-weather seam
  - completed the Phase 2 GFS NOMADS weather download follow-up with a live-capable NOMADS provider adapter, managed preparation script, checked-in NOMADS source-manifest fixture, and digest-matched emission through both fixture-backed and live-download paths
  - completed the Phase 2 GFS NOMADS cycle-discovery follow-up with a latest-cycle selector, deterministic local listing fixtures, official listing-backed live discovery, and digest-matched emission through both fixture-backed and live latest-cycle paths
  - completed the Phase 2 HRRR NOMADS weather adapter follow-up with an HRRR CONUS provider adapter, managed preparation script, checked-in HRRR GRIB subset and listing fixtures, and digest-matched emission through explicit-cycle, fixture-backed latest-cycle, and live latest-cycle paths
  - completed the Phase 2 LANDFIRE landscape adapter follow-up with a provider-specific source manifest, checked-in direct-fuel sample fixture, auto-generated identity mapping, and a managed preparation wrapper on top of the existing GeoTIFF seam
  - completed the Phase 2 LFPS remote-download follow-up with a live-capable LFPS source manifest, managed preparation wrapper, checked-in LFPS-style multiband archive fixture, live `healthCheck` reachability validation, and digest-matched package emission
  - completed the Phase 2 LFPS operational hardening follow-up with catalog-backed layer resolution, persisted run metadata, archive reuse, and an alias-resolution LFPS fixture on top of the same preparation seam
  - completed Phase 3 messaging contract, bridge runtime, reference client, and managed protocol smoke path
  - completed Phase 4 Unreal client with repo-owned project, managed editor build, and headless smoke validation
  - completed bounded terrain wind correction, active-tile-aware moisture, gridded weather ingest, and the accepted Phase 6 performance follow-ups through the CFL-sampling baseline
  - completed the module-level documentation follow-up with user-facing and developer-facing readmes for each top-level repo area
- Current status:
  - clean `master` at `6796629` before starting this slice
  - runtime ingest remains manifest-driven Arc ASCII at load time
  - optional offline raw-GeoTIFF reprojection/alignment is now available through the managed `install_gis_deps` and `prepare_landscape_geotiff` workflow
  - optional offline weather preprocessing is now available through the managed `install_gis_deps`, `prepare_weather_geotiff`, and `prepare_weather_raster` workflows, with the GeoTIFF entrypoint preserved as a compatibility wrapper on top of the generalized raster-weather implementation
  - provider-specific LANDFIRE preparation is now available through the managed `prepare_landscape_landfire` workflow on top of the same offline seam
  - WSL is now a validated editing surface for this repo, while managed build/test still runs through the Windows PowerShell entrypoints
  - bounded local LANDFIRE bundle autodiscovery is now available through the managed `prepare_landscape_landfire_bundle` workflow on top of the same offline seam
  - operationally hardened LFPS remote download automation is now available through the managed `prepare_landscape_landfire_lfps` workflow on top of the same offline seam, with catalog-backed layer resolution, `lfps_run.json` metadata, resume/reuse controls, and checked-in archive plus products-catalog fixtures for deterministic validation
  - bounded local GRIB weather metadata autodiscovery is now available through the managed `prepare_weather_grib` workflow on top of the current raster-weather seam
  - bounded provider-side GFS/NOMADS weather download automation plus latest-available cycle discovery are now available through the managed `prepare_weather_gfs_nomads` workflow on top of the current raster-weather and GRIB seams
  - bounded provider-side HRRR/NOMADS weather download automation plus latest-available cycle discovery are now available through the managed `prepare_weather_hrrr_nomads` workflow on top of those same seams
  - top-level module directories now have paired user-facing and developer-facing readmes for navigation and maintenance notes
  - the immediate release-readiness cleanup list is now:
    - clear queued commands during engine reinitialization
    - make `buildFrameDelta()` stop replaying old `applied_commands`
    - reclaim disconnected bridge sessions before runtime shutdown
    - fast-forward idle time when only future scheduled commands remain
  - the remaining weather gap is broader provider coverage beyond GFS and HRRR, while live LFPS end-to-end submit smoke still depends on a user-owned email address plus the external job queue
- Validation status:
  - clean `master` at `6796629` before this slice
  - `scripts\test.ps1 -Configuration Debug`: passed
  - `scripts\ingest_smoke.ps1 -Configuration Debug`: `digest=d90591dcdc092a2c`
  - `scripts\protocol_smoke.ps1 -Configuration Debug`: passed with `PROTOCOL_CLIENT_SUCCESS`
  - `scripts\smoke_demo.ps1 -Configuration Debug`: passed and reached the normal 720 s summary
  - module doc-pair presence check returned `OK` for `include`, `src`, `scripts`, `tools`, `tests`, `examples`, `data`, `docs`, and `ue_client`
  - `README.md` now includes a `## Module Docs` index pointing at each module's `README.md` and `README.dev.md`
  - live `curl -fsSL https://lfps.usgs.gov/api/healthCheck`: `{"message":"The service is up","success":true}`
  - live `curl -fsSL https://lfps.usgs.gov/api/products`: reachable and returned `LFPS_PRODUCTS count=130`
  - Windows-side rasterio driver probe: `{'GTiff': 'GeoTIFF', 'netCDF': 'Network Common Data Format', 'GRIB': 'GRIdded Binary (.grb, .grb2)'}`
  - Windows-side NetCDF probe: rasterio opened `NETCDF:"E:\wildfiresim\out\netcdf_probe.nc":wind_u` as `netCDF 4 3 2 EPSG:32610`
  - Windows-side rasterio install includes packaged `gdal_data` under `C:\Users\inc\anaconda3\Lib\site-packages\rasterio\gdal_data`
  - historical NOMADS GFS filter downloads for `gfs.t00z.pgrb2.0p25.f000` and `f001` on March 12, 2026 succeeded locally against `https://nomads.ncep.noaa.gov/cgi-bin/filter_gfs_0p25.pl`
  - live NOMADS directory listings on March 16, 2026 exposed dated `gfs.YYYYMMDD/` directories, dated cycle directories, and publish-ready `gfs.tHHz.pgrb2.0p25.f000` listings under `.../atmos/`
  - live NOMADS HRRR surfaces on March 16, 2026 exposed `https://nomads.ncep.noaa.gov/cgi-bin/filter_hrrr_2d.pl`, dated `hrrr.YYYYMMDD` product listings, and `hrrr.tHHz.wrfsfcfFF.grib2` publish-ready files under the `conus/` listing
  - `scripts\install_gis_deps.ps1`: `GIS_DEPS_READY rasterio=1.4.4`
  - `scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug`: `LANDFIRE_LFPS_READY ... download_mode=archive job_id=offline layers=7 catalog_source=explicit`, `LANDFIRE_SOURCE_READY ... fuel_ids=9`, `GEOTIFF_SOURCE_READY ... width=4 height=3 cell_size_m=30`, `LANDSCAPE_PACKAGE_READY ... mapped_cells=11 nodata_cells=1`
  - `scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug -SourceManifest data\fixtures\landfire_lfps_sample\landfire_lfps_source_resolved.manifest -DownloadArchive data\fixtures\landfire_lfps_sample\landfire_lfps_download.zip -OutputDir out\prepared_landscape_landfire_lfps_alias\Debug\ingest_sample`: `LANDFIRE_LFPS_READY ... download_mode=archive job_id=offline layers=7 catalog_source=E:\wildfiresim\data\fixtures\landfire_lfps_sample\products_catalog.json`
  - `scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug -SourceManifest data\fixtures\landfire_lfps_sample\landfire_lfps_source_resolved.manifest -DownloadArchive data\fixtures\landfire_lfps_sample\landfire_lfps_download.zip -OutputDir out\prepared_landscape_landfire_lfps_alias\Debug\ingest_sample -ReuseExistingArchive`: `LANDFIRE_LFPS_READY ... download_mode=cache job_id=offline layers=7`, `LANDFIRE_LFPS_LANDSCAPE_READY ... download_mode=cache`
  - `scripts\prepare_landscape_landfire_bundle.ps1 -Configuration Debug`: `LANDFIRE_BUNDLE_READY ... slope_mode=direct_components discovered_layers=7`, `LANDFIRE_SOURCE_READY ... fuel_ids=9`, `GEOTIFF_SOURCE_READY ... width=4 height=3 cell_size_m=30`, `LANDSCAPE_PACKAGE_READY ... mapped_cells=11 nodata_cells=1`
  - `scripts\prepare_weather_geotiff.ps1 -Configuration Debug`: `RASTER_WEATHER_READY ... source_format=wf_geotiff_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
  - `scripts\prepare_weather_raster.ps1 -Configuration Debug`: `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
  - `scripts\prepare_weather_grib.ps1 -Configuration Debug`: `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `GRIB_WEATHER_PACKAGE_READY ...`
  - `scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug`: `GFS_NOMADS_READY ... download_mode=fixture cycle_selector=explicit cycle_date_utc=20260312 cycle_hour_utc=00 files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `GFS_NOMADS_WEATHER_PACKAGE_READY ... download_mode=fixture cycle_selector=explicit cycle_date_utc=20260312 cycle_hour_utc=00`
  - `scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle`: `GFS_NOMADS_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260312 cycle_hour_utc=00 files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `GFS_NOMADS_WEATHER_PACKAGE_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260312 cycle_hour_utc=00`
  - `scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle -UseLiveDownload -OutputDir out\prepared_weather_gfs_nomads_latest_live\Debug\ingest_sample`: `GFS_NOMADS_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12 files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `GFS_NOMADS_WEATHER_PACKAGE_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12`
  - `scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug`: `HRRR_NOMADS_READY ... download_mode=fixture cycle_selector=explicit cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `HRRR_NOMADS_WEATHER_PACKAGE_READY ... download_mode=fixture cycle_selector=explicit cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus`
  - `scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle -OutputDir out\prepared_weather_hrrr_nomads_latest\Debug\ingest_sample`: `HRRR_NOMADS_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `HRRR_NOMADS_WEATHER_PACKAGE_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus`
  - `scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle -UseLiveDownload -OutputDir out\prepared_weather_hrrr_nomads_latest_live\Debug\ingest_sample`: `HRRR_NOMADS_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=17 domain=conus files=2`, `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`, `HRRR_NOMADS_WEATHER_PACKAGE_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=17 domain=conus`
  - `scripts\prepare_weather_raster.ps1 -Configuration Debug -SourceManifest out\prepared_weather_grib\Debug\ingest_sample\generated\weather_raster_source.manifest -OutputDir out\prepared_weather_grib_rerun\Debug\ingest_sample`: `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
  - `scripts\prepare_landscape_geotiff.ps1 -Configuration Debug`: `GEOTIFF_SOURCE_READY ... width=4 height=3 cell_size_m=30`, `LANDSCAPE_PACKAGE_READY ... mapped_cells=11 nodata_cells=1`
  - `scripts\prepare_landscape_landfire.ps1 -Configuration Debug`: `LANDFIRE_SOURCE_READY ... fuel_ids=9`, `GEOTIFF_SOURCE_READY ... width=4 height=3 cell_size_m=30`, `LANDSCAPE_PACKAGE_READY ... mapped_cells=11 nodata_cells=1`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps\Debug\ingest_sample\landscape\landscape.manifest`: `digest=d90591dcdc092a2c`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps_alias\Debug\ingest_sample\landscape\landscape.manifest`: `digest=d90591dcdc092a2c`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_bundle\Debug\ingest_sample\landscape\landscape.manifest`: `digest=d90591dcdc092a2c`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_geotiff\Debug\ingest_sample\weather\weather.manifest`: `digest=81ab3321ce84a3af`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_raster\Debug\ingest_sample\weather\weather.manifest`: `digest=81ab3321ce84a3af`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_grib\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_grib_rerun\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads_latest_live\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_hrrr_nomads\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_hrrr_nomads_latest\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_hrrr_nomads_latest_live\Debug\ingest_sample\weather\weather.manifest`: `digest=bc31a3138ee807f7`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Weather data\fixtures\ingest_sample\weather_gridded.manifest`: `digest=81ab3321ce84a3af`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire\Debug\ingest_sample\landscape\landscape.manifest`: `digest=d90591dcdc092a2c`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_geotiff\Debug\ingest_sample\landscape\landscape.manifest`: `digest=d90591dcdc092a2c`
  - `scripts\ingest_smoke.ps1 -Configuration Debug -Manifest data\fixtures\ingest_sample\landscape_direct.manifest`: `digest=d90591dcdc092a2c`
  - alias-resolution metadata recorded resolved layers under `out\prepared_landscape_landfire_lfps_alias\Debug\ingest_sample\lfps\lfps_run.json`
  - WSL via `pwsh.exe`: managed `configure`, `build -Configuration Debug`, `test -Configuration Debug`, `ingest_smoke -Configuration Debug`, `benchmark -Configuration Debug -List`, and `smoke_demo -Configuration Debug` all succeeded locally on March 16, 2026
- Next gate:
  - fix the four recorded release-readiness cleanup items before making a `v1` tag call

## Scratch Pad

2026-03-16 15:08 CDT
phase 2 HRRR NOMADS weather adapter validated locally on top of d2c4d8b
explicit-cycle and fixture-backed latest-cycle resolution both used 20260316/12 while live latest-cycle resolution used 20260316/17 from the official HRRR listings

