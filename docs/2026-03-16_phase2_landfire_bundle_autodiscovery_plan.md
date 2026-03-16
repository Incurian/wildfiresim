# Phase 2 LANDFIRE Bundle Autodiscovery Plan

## Overview

This slice adds bounded local LANDFIRE bundle automation on top of the existing provider-specific LANDFIRE manifest seam.

The repo can already prepare a landscape package from an explicit `wf_landfire_landscape_source_v1` manifest. The remaining smaller gap before any real networked downloader is local bundle intake: accept a LANDFIRE-style directory or zip archive, autodiscover the provider raster layers by filename, emit the existing LANDFIRE source manifest, and then reuse the current preparation path unchanged.

## Scope

Included:

- add a repo-owned Python tool that accepts a local LANDFIRE-style directory or `.zip` archive and autodiscovers the provider raster layers needed for the existing LANDFIRE manifest
- emit a generated `wf_landfire_landscape_source_v1` manifest rather than changing the downstream runtime or generic GeoTIFF seams
- support direct-slope component autodiscovery first, with slope/aspect autodiscovery as a fallback when present
- add a managed PowerShell wrapper for the bundle-driven preparation path
- add a checked-in reproducible sample bundle archive for smoke validation
- update workflow, ingest-contract, and handoff docs for the new local bundle seam

Deferred:

- remote LANDFIRE download automation or service integration
- authentication, retries, or caching for external downloads
- raw operational weather-product parsing beyond the already-landed raw-weather GeoTIFF seam
- broad provider-variant heuristics beyond the bounded filename patterns in this slice

Excluded:

- runtime solver changes
- new GIS dependencies beyond the existing optional `rasterio` toolchain
- direct network access inside the new tool

## Design Decisions And Rationale

- Keep the runtime seam unchanged. The new bundle tool should only emit a generated `wf_landfire_landscape_source_v1` manifest and reuse the existing LANDFIRE, GeoTIFF, and package builders.
- Bound autodiscovery to local directory and zip inputs. That removes repetitive manifest authoring without coupling the slice to network services.
- Match layers through explicit filename tokens rather than reading provider metadata sidecars. This keeps the first autodiscovery slice reviewable and fixture-driven.
- Prefer direct slope-component rasters when both `slope_x_permille` and `slope_y_permille` can be discovered; otherwise fall back to `slope_degrees` plus `aspect_degrees`; otherwise derive slope from elevation.
- Keep the sample bundle small and deterministic by building it from the existing checked-in GeoTIFF fixture surfaces with provider-style filenames.

## Implementation Details

- `tools/prepare_landscape_landfire_bundle.py`: bundle extraction, raster autodiscovery, and generated LANDFIRE source-manifest emission
- `scripts/prepare_landscape_landfire_bundle.ps1`: managed end-to-end wrapper for the local bundle workflow
- `data/fixtures/landfire_bundle_sample/`: checked-in LANDFIRE-style sample bundle archive
- `README.md`, `docs/landscape_weather_ingest.md`, `docs/toolchain_and_determinism.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, `AGENTS.md`: record the new local bundle workflow and clarify the remaining remote-download gap

Autodiscovery responsibilities:

- accept either a local directory or `.zip` archive path
- recursively scan for raster files and match exactly one file for each required LANDFIRE role
- emit a generated `landfire_source.manifest` that points at the discovered rasters
- report the chosen slope mode and discovered file count in the readiness output

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_bundle.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_bundle\Debug\ingest_sample\landscape\landscape.manifest`
- compare the emitted-package ingest smoke digest against the checked-in direct-ingest fixture digest

## Current Status

- the local LANDFIRE bundle autodiscovery slice is complete locally
- validation is complete for the managed bundle workflow plus digest-matched ingest smoke against the checked-in direct fixture

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Implement the local LANDFIRE bundle autodiscovery tool
- [x] Add the managed preparation script and checked-in sample bundle fixture
- [x] Validate the end-to-end bundle-to-landscape-package workflow
- [x] Update the repo docs and current handoff
- [ ] Create a post-validation checkpoint commit for the completed slice

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_bundle.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_bundle\Debug\ingest_sample\landscape\landscape.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest data\fixtures\ingest_sample\landscape_direct.manifest`
- emitted-package ingest smoke digest matched the checked-in direct fixture: `d90591dcdc092a2c`

## Documentation Updates

- update `README.md` with the local LANDFIRE bundle preparation workflow
- update `docs/landscape_weather_ingest.md` with the bundle autodiscovery contract and smoke path
- update `docs/toolchain_and_determinism.md` with the managed validation command
- update `MODEL_NOTES.md` and `CODEX_HANDOVER.md` to reflect the new local bundle seam and the remaining remote-download gap
- update `docs/wildfire_sim_development_plan.md` and `AGENTS.md` so the next data-pipeline gate is accurate
