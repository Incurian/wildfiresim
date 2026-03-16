# Phase 2 LANDFIRE LFPS Remote Download Automation Plan

## Overview

This slice adds true remote LANDFIRE Product Service automation on top of the existing provider-specific LANDFIRE preparation seam.

The repo can already prepare a runtime landscape package from an explicit `wf_landfire_landscape_source_v1` manifest and can now autodiscover a local LANDFIRE bundle archive. The remaining data-pipeline gap is the networked step before that seam: submit a LANDFIRE Product Service job, wait for completion, download the returned archive, convert the product into the existing LANDFIRE manifest format, and then reuse the current preparation path unchanged.

## Scope

Included:

- add an LFPS-specific source-manifest format that records the remote job inputs needed for the engine-required LANDFIRE layers
- add a repo-owned Python tool that can either submit and poll a live LFPS job or replay a checked-in LFPS-style download archive for deterministic local validation
- extract the returned LFPS archive, split the multiband GeoTIFF into per-layer rasters, and emit a generated `wf_landfire_landscape_source_v1` manifest
- add a managed PowerShell wrapper for the end-to-end LFPS-to-landscape-package workflow
- add a checked-in LFPS-style archive fixture that reproduces the existing direct-ingest landscape smoke digest
- update workflow, ingest-contract, and handoff docs for the new remote LANDFIRE seam

Deferred:

- live end-to-end submit/poll/download smoke coverage that depends on a user-owned email address and an external long-running job
- persistent download caching, retry policies, or resumable job recovery
- automatic LFPS layer-catalog discovery or release-version selection
- broader operational weather-product parsing beyond the already-landed raw-weather GeoTIFF seam

Excluded:

- runtime solver changes
- network access inside the simulation loop
- direct support for provider outputs other than the current LFPS zip plus multiband GeoTIFF shape

## Design Decisions And Rationale

- Keep the runtime seam unchanged. The new LFPS tool should only emit a generated `wf_landfire_landscape_source_v1` manifest and then reuse the existing LANDFIRE, GeoTIFF, and landscape-package tools.
- Keep the requested LFPS layer codes explicit in the source manifest instead of hardcoding a specific LANDFIRE release. This avoids baking a dated product version into the tooling while keeping the band-to-role mapping deterministic.
- Support both live and offline input modes in one tool. Live mode closes the real remaining automation gap, while offline archive replay keeps the slice locally testable and reviewable without depending on a remote job queue or a user email address.
- Prefer GeoTIFF band descriptions when the downloaded product provides them, but fall back to the explicit requested layer order from the source manifest. This keeps the first live slice bounded without trusting undocumented metadata to always exist.
- Keep the checked-in LFPS fixture small and deterministic by building it from the existing raster fixture surfaces and wrapping them in an LFPS-style multiband archive.

## Implementation Details

- `tools/prepare_landscape_landfire_lfps.py`: LFPS source-manifest parsing, live submit/status/download support, archive extraction, multiband split, and generated LANDFIRE source-manifest emission
- `scripts/prepare_landscape_landfire_lfps.ps1`: managed end-to-end wrapper for the LFPS workflow
- `data/fixtures/landfire_lfps_sample/`: checked-in LFPS-style source manifest plus sample downloaded archive for deterministic validation
- `README.md`, `docs/landscape_weather_ingest.md`, `docs/toolchain_and_determinism.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, `AGENTS.md`: record the new workflow and clarify what remains deferred around live external validation

LFPS source-manifest responsibilities:

- record the LFPS request inputs needed for `Email`, `Area_Of_Interest`, coordinate system, projection, resolution, resampling, and the exact layer codes for the engine-required LANDFIRE fields
- keep layer-role mapping explicit for `elevation_m`, `slope_degrees`, `aspect_degrees`, `fuel_model_id`, `canopy_cover_pct`, `canopy_base_height_dm`, and `canopy_bulk_density_gpm3`
- optionally allow a local archive override at invocation time so the same manifest can be used for deterministic offline validation

Generated output responsibilities:

- store the downloaded or replayed LFPS archive under the tool output directory
- extract the LFPS zip and locate the multiband GeoTIFF product
- emit single-band GeoTIFFs for the required engine layers
- emit a generated `wf_landfire_landscape_source_v1` manifest that points at those single-band rasters

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps\Debug\ingest_sample\landscape\landscape.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest data\fixtures\ingest_sample\landscape_direct.manifest`
- compare the emitted-package ingest smoke digest against the checked-in direct-ingest fixture digest
- supplement the local validation with a live LFPS `healthCheck` reachability probe when shell networking is available

## Current Status

- the LFPS remote download automation slice is complete locally
- validation is complete for the managed LFPS workflow, the checked-in LFPS-style archive fixture, and digest-matched ingest smoke against the checked-in direct landscape fixture

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Implement the LFPS downloader/preparation tool
- [x] Add the managed preparation script and checked-in LFPS-style sample archive
- [x] Validate the end-to-end LFPS-to-landscape-package workflow
- [x] Update the repo docs and current handoff
- [ ] Create a post-validation checkpoint commit for the completed slice

## Validation Evidence

- `curl -fsSL https://lfps.usgs.gov/api/healthCheck`
- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps\Debug\ingest_sample\landscape\landscape.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest data\fixtures\ingest_sample\landscape_direct.manifest`
- live `healthCheck` returned `{"message":"The service is up","success":true}`
- emitted-package ingest smoke digest matched the checked-in direct fixture: `d90591dcdc092a2c`

## Documentation Updates

- update `README.md` with the LFPS preparation workflow
- update `docs/landscape_weather_ingest.md` with the LFPS source-manifest contract and smoke path
- update `docs/toolchain_and_determinism.md` with the new managed validation path and the live `healthCheck` note
- update `MODEL_NOTES.md` and `CODEX_HANDOVER.md` to reflect the new remote LANDFIRE seam and any remaining live-service limitations
- update `docs/wildfire_sim_development_plan.md` and `AGENTS.md` so the next data-pipeline gate is accurate
