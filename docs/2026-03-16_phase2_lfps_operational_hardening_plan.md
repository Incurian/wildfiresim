# Phase 2 LFPS Operational Hardening Plan

## Overview

This slice hardens the existing LFPS preparation workflow without changing the runtime ingest seam.

The repo already has a working LFPS submit/status/download tool plus an archive-backed deterministic fixture. The remaining LFPS-specific work that can be closed locally is operational: make live runs less brittle, make interrupted runs resumable, persist enough metadata for recovery and review, and remove the need to hardcode dated layer codes when the live LFPS catalog can resolve current products for us.

## Scope

Included:

- add retry/backoff handling around LFPS health-check, submit, status, products-catalog, and download requests
- add persisted LFPS run metadata that records resolved layers, job progress, download details, and emitted outputs
- add resumable live-job recovery through an explicit resume job ID path
- add optional LFPS products-catalog layer resolution so manifests can use stable acronyms instead of dated layer codes
- add a deterministic local products-catalog fixture plus an alias-based LFPS source manifest for offline validation
- update the managed PowerShell wrapper and repo docs for the hardened LFPS workflow

Deferred:

- live end-to-end submit/poll/download smoke that depends on a user-owned email address and the external LFPS queue
- provider outputs other than the current LFPS zip plus multiband GeoTIFF shape
- broader operational weather-product parsing beyond the already-landed raw-weather GeoTIFF seam

Excluded:

- runtime solver changes
- network access inside the simulation loop
- a full local mock LFPS service

## Design Decisions And Rationale

- Keep the runtime seam unchanged. The hardened LFPS tool should still emit a generated `wf_landfire_landscape_source_v1` manifest and then reuse the existing LANDFIRE preparation path.
- Keep deterministic validation first-class. Products-catalog resolution should be able to use a checked-in local JSON fixture so the new alias path is testable without live networking.
- Resolve layers only when the source manifest opts in. Existing exact-code manifests should keep working unchanged.
- Persist run metadata as a repo-readable JSON file under the LFPS output directory so interrupted live runs can be resumed deliberately and postmortems do not depend on terminal scrollback.
- Resume should be explicit through a job ID instead of trying to infer intent from a partially populated output directory.

## Implementation Details

- `tools/prepare_landscape_landfire_lfps.py`: add request retry/backoff, optional health-check preflight, products-catalog loading and alias resolution, persisted run metadata, and resume-by-job-ID support
- `scripts/prepare_landscape_landfire_lfps.ps1`: expose the new resume and request-hardening options while preserving the existing deterministic archive-backed default
- `data/fixtures/landfire_lfps_sample/`: add a checked-in LFPS products catalog JSON fixture and an alias-based source manifest that exercises layer resolution without network access
- `README.md`, `docs/landscape_weather_ingest.md`, `docs/toolchain_and_determinism.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, `AGENTS.md`: record the hardened workflow and update the remaining LFPS/weather gates

LFPS hardening responsibilities:

- preflight the live service with `healthCheck` unless explicitly skipped
- retry transient LFPS request failures with bounded backoff
- persist LFPS run state in a JSON metadata file that includes job ID, status history, resolved layers, download mode, archive path, and emitted outputs
- allow a later rerun to resume polling and download from a previously recorded job ID
- resolve acronym-based layer requests through the LFPS products catalog when requested, with optional per-layer version filters and a local catalog override for deterministic validation

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug -SourceManifest data\fixtures\landfire_lfps_sample\landfire_lfps_source_resolved.manifest -DownloadArchive data\fixtures\landfire_lfps_sample\landfire_lfps_download.zip -OutputDir out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps\Debug\ingest_sample\landscape\landscape.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample\landscape\landscape.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest data\fixtures\ingest_sample\landscape_direct.manifest`
- `curl -fsSL https://lfps.usgs.gov/api/healthCheck`
- `curl -fsSL https://lfps.usgs.gov/api/products`
- compare both emitted-package ingest smoke digests against the checked-in direct-ingest fixture digest

## Current Status

- the LFPS operational hardening slice is complete locally
- validation is complete for the managed archive-backed workflow, the new alias-resolution fixture, the archive-reuse path, and digest-matched ingest smoke against the checked-in direct landscape fixture

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Implement LFPS request hardening, metadata persistence, and resume support
- [x] Implement optional LFPS products-catalog layer resolution
- [x] Add the deterministic products-catalog fixture and alias-based source manifest
- [x] Validate the hardened LFPS workflow and alias-resolution smoke path
- [x] Update the repo docs and current handoff
- [x] Create a post-validation checkpoint commit for the completed slice

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug -SourceManifest data\fixtures\landfire_lfps_sample\landfire_lfps_source_resolved.manifest -DownloadArchive data\fixtures\landfire_lfps_sample\landfire_lfps_download.zip -OutputDir out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug -SourceManifest data\fixtures\landfire_lfps_sample\landfire_lfps_source_resolved.manifest -DownloadArchive data\fixtures\landfire_lfps_sample\landfire_lfps_download.zip -OutputDir out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample -ReuseExistingArchive`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps\Debug\ingest_sample\landscape\landscape.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample\landscape\landscape.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest data\fixtures\ingest_sample\landscape_direct.manifest`
- `curl -fsSL https://lfps.usgs.gov/api/healthCheck`
- `curl -fsSL https://lfps.usgs.gov/api/products`
- `scripts\install_gis_deps.ps1`: `GIS_DEPS_READY rasterio=1.4.4`
- default archive-backed LFPS prep: `LANDFIRE_LFPS_READY ... download_mode=archive job_id=offline layers=7 catalog_source=explicit`
- alias-backed LFPS prep: `LANDFIRE_LFPS_READY ... download_mode=archive job_id=offline layers=7 catalog_source=E:\wildfiresim\data\fixtures\landfire_lfps_sample\products_catalog.json`
- archive-reuse validation: `LANDFIRE_LFPS_READY ... download_mode=cache job_id=offline layers=7`
- alias metadata recorded resolved layers in `out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample\lfps\lfps_run.json`
- emitted-package ingest smoke digest matched the checked-in direct fixture for both LFPS outputs: `d90591dcdc092a2c`

## Documentation Updates

- update `README.md` with the hardened LFPS workflow and new wrapper options
- update `docs/landscape_weather_ingest.md` with the products-catalog, metadata, and resume semantics
- update `docs/toolchain_and_determinism.md` with the additional LFPS validation path
- update `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, and `AGENTS.md` so LFPS is treated as operationally hardened and the next data-pipeline gate is weather
