# Phase 2 Vegetation Scenario Package Builder Plan

## Overview

This slice adds the first repo-owned path from an existing vegetation-class raster to a runnable `wildfiresim` landscape package.

The current runtime can already ingest a standard `wf_landscape_manifest_v1` package built from aligned Arc ASCII rasters, but users still need to hand-produce the `fuel_model_id` raster outside the repo. That is the missing step for practical scenario generation from vegetation maps. This slice adds an offline builder that maps vegetation classes into Scott/Burgan fuel IDs using an explicit mapping CSV, packages the referenced rasters, and emits a standard runtime landscape manifest without changing the runtime ingest seam.

## Scope

Included:

- a source-manifest format for vegetation-class-driven landscape packaging
- a repo-owned mapping CSV format from source vegetation IDs to runtime `fuel_model_id` values
- an offline builder that reads the source manifest, validates geometry, maps vegetation IDs, and writes a standard `wf_landscape_manifest_v1` package
- a repo-owned CLI tool and managed script entrypoint for the builder
- checked-in fixture coverage proving the emitted package loads through the existing ingest path
- documentation updates describing the new scenario-generation workflow and its current limits

Deferred:

- raw GeoTIFF parsing in this repo
- reprojection or alignment of mismatched source rasters
- provider-specific LANDFIRE download automation
- weather-package generation beyond the existing weather ingest contract
- embedded heuristics for generic vegetation products without an explicit user-supplied mapping table

Excluded:

- runtime GIS parsing inside the solver loop
- replacing the current manifest-driven ingest format
- historical calibration or validation work
- further fire-physics model upgrades

## Design Decisions And Rationale

- Keep the runtime ingest contract unchanged. The output of this slice remains a standard `wf_landscape_manifest_v1` package.
- Require an explicit mapping CSV instead of baking provider-specific vegetation heuristics into the runtime. That keeps provenance auditable and avoids pretending that generic land-cover classes map cleanly to fuel models by magic.
- Start with already aligned Arc ASCII source rasters. That delivers real scenario-generation value without forcing a raw-GIS dependency into the repo immediately.
- Emit a self-contained output package so downstream users can hand the result directly to existing ingest and smoke tooling.
- Validate the emitted package by loading it through the current ingest path rather than inventing a second validation seam.

## Implementation Details

Expected touched surfaces:

- `include/wf/scenario_prep.hpp`, `src/scenario_prep.cpp`: source manifest parsing, mapping CSV loading, geometry validation, and package emission
- `tools/wf_prepare_landscape_main.cpp`: CLI entrypoint for landscape package generation
- `scripts/prepare_landscape.ps1`: managed wrapper around the new tool
- `tests/test_scenario_prep.cpp`: fixture-backed package-generation coverage
- `data/fixtures/ingest_sample/`: reuse existing aligned layers plus add a vegetation-class raster and mapping CSV fixture
- `README.md`, `docs/landscape_weather_ingest.md`, `CODEX_HANDOVER.md`, `AGENTS.md`: workflow and handoff updates

Proposed source-manifest responsibilities:

- point to a vegetation-class raster plus a mapping CSV
- point to the same supporting aligned terrain/canopy rasters already required by the runtime package
- preserve the same slope-mode choices already supported by runtime ingest
- allow the builder to emit a ready-to-run output directory containing `landscape.manifest` and `fuel_model_id.asc`

## Testing Strategy

- add deterministic mapping tests for vegetation ID to `fuel_model_id` conversion
- add fixture-backed output-package tests that compare the emitted package against the existing ingest fixture geometry and mapped fuel IDs
- load the emitted package through `loadLandscapeFromManifestPath(...)` and run the existing engine smoke path on it
- run the managed configure/build/test workflow plus the new managed landscape-prep script

## Current Status

- implemented and validated locally
- the roadmap now defers additional fire-physics work, making this data-pipeline slice the current priority

## Validation Evidence

Managed workflow used:

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape\Debug\ingest_sample\landscape.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest data\fixtures\ingest_sample\landscape_direct.manifest`

Observed outputs:

- `LANDSCAPE_PACKAGE_READY ... width=4 height=3 cell_size_m=30 mapped_cells=11 nodata_cells=1`
- emitted-package smoke: `INGEST_SMOKE ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=d90591dcdc092a2c`
- reference-fixture smoke: `INGEST_SMOKE ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=d90591dcdc092a2c`
- repo-owned tests passed through `scripts\test.ps1`

## Risks And Open Questions

- source products that are not already aligned Arc ASCII exports remain out of scope for this slice
- generic vegetation classifications may still require subjective mapping decisions; the mapping CSV keeps those decisions explicit but does not remove the underlying ambiguity
- if users need reprojection next, that should be a follow-up slice rather than a hidden expansion of this one

## Implementation Checklist

- [x] Create and register the focused plan
- [x] Add source-manifest and mapping-table parsing support
- [x] Implement the offline package builder and CLI entrypoint
- [x] Add fixture-backed regression coverage for emitted packages
- [x] Add the managed script wrapper and document the workflow
- [x] Run targeted validation for the new slice
- [x] Commit a validated checkpoint for the slice

## Documentation Updates

- update `AGENTS.md` current workstream and handoff when the plan is created and as the slice advances
- update `docs/wildfire_sim_development_plan.md` to point at this Phase 2 follow-up slice
- update `README.md` and `docs/landscape_weather_ingest.md` when the workflow lands
- update `CODEX_HANDOVER.md` when the new tool becomes part of the active baseline


