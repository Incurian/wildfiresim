# Phase 2 GeoTIFF Ingest Via Rasterio Plan

## Overview

This slice adds the first raw-raster ingest path to the repo by introducing an optional Python GIS toolchain based on `rasterio`.

The repo could already ingest aligned Arc ASCII landscape packages and, in the prior follow-up, build those packages from aligned vegetation-class rasters. This slice closes the next data-pipeline gap by handling raw GeoTIFF reprojection, alignment, resampling, and nodata management offline. The GIS complexity stays out of the C++ runtime: a Python tool converts raw GeoTIFF inputs into the existing Arc ASCII vegetation-source package, then the existing `wildfire_prepare_landscape` tool emits the final runtime landscape manifest.

## Scope

Included:

- add an optional Python GIS dependency specification centered on `rasterio`
- add a repo-owned Python tool that reads a GeoTIFF source manifest, reprojects and aligns source rasters, and emits aligned Arc ASCII intermediate layers
- reuse the existing vegetation-package builder for fuel mapping and final landscape-manifest emission
- add managed PowerShell entrypoints for dependency install and GeoTIFF preparation
- add a reproducible sample GeoTIFF fixture and a documented smoke path for the new workflow
- update docs and handoff text to make the new dependency and workflow explicit

Deferred:

- LANDFIRE download automation
- direct operational weather-product ingest through the same GIS path
- non-GeoTIFF raw raster formats beyond what `rasterio` already handles naturally
- broad Python test infrastructure beyond the smoke path needed for this slice

Excluded:

- linking GDAL directly into the C++ engine build
- runtime GIS parsing in the solver loop
- further fire-physics changes
- packaged Unreal workflow work

## Design Decisions And Rationale

- Keep GIS handling offline and optional. The core engine and CMake build remain free of rasterio/GDAL linkage.
- Use `rasterio` as the repo's first GIS dependency because it gives the project GeoTIFF I/O, reprojection, resampling, and affine/grid control from Python without expanding the C++ toolchain.
- Reuse the existing `wildfire_prepare_landscape` builder instead of duplicating fuel mapping and manifest emission in Python.
- Keep the output seam identical to the current runtime contract: a standard `wf_landscape_manifest_v1` package.
- Keep the dependency isolated behind a dedicated install script and managed smoke path so users who only need the Arc ASCII workflow do not pay for the GIS stack.
- Install into the active Python environment instead of a repo-local target directory because the local Windows/rasterio wheel layout proved more reliable that way in this environment.

## Implementation Details

Touched surfaces:

- `requirements-gis.txt`: optional GIS Python dependency pinning
- `tools/prepare_landscape_geotiff.py`: GeoTIFF source-manifest parser plus reprojection/alignment/export logic
- `scripts/install_gis_deps.ps1`: dependency-install and import-verification wrapper for the GIS toolchain
- `scripts/prepare_landscape_geotiff.ps1`: managed end-to-end wrapper for GeoTIFF ingestion
- `data/fixtures/geotiff_sample/`: reproducible raw-raster fixture for the smoke path
- `README.md`, `docs/landscape_weather_ingest.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `AGENTS.md`: workflow and dependency updates

GeoTIFF source-manifest responsibilities:

- point to the raw vegetation GeoTIFF, mapping CSV, and supporting terrain/canopy GeoTIFFs
- identify the target grid raster that defines reprojection, extent, and output cell size
- preserve the same slope-mode choices as the aligned vegetation-source manifest where feasible, including derived slope from DEM
- emit aligned Arc ASCII intermediate layers plus a generated vegetation-source manifest for the existing builder

## Testing Strategy

- run the managed GIS dependency install script against the active Python environment
- run the GeoTIFF preparation script against the checked-in sample raw fixture
- run the existing `scripts\ingest_smoke.ps1` path against the emitted final landscape package
- compare the emitted-package smoke digest against the checked-in direct-ingest reference fixture

## Current Status

- completed and validated locally on March 16, 2026

## Validation Evidence

Managed commands run successfully:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_geotiff.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_geotiff\Debug\ingest_sample\landscape\landscape.manifest
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest data\fixtures\ingest_sample\landscape_direct.manifest
```

Observed outputs:

- `GIS_DEPS_READY rasterio=1.4.4`
- `GEOTIFF_SOURCE_READY ... width=4 height=3 cell_size_m=30`
- `LANDSCAPE_PACKAGE_READY ... width=4 height=3 cell_size_m=30 mapped_cells=11 nodata_cells=1`
- emitted-package ingest smoke digest: `d90591dcdc092a2c`
- direct-fixture ingest smoke digest: `d90591dcdc092a2c`

The raw-GeoTIFF preparation path therefore reproduces the checked-in aligned-fixture ingest smoke output after reprojection/alignment and package emission.

## Risks And Open Questions

- LANDFIRE/provider-specific automation is still missing on top of the new raw-raster seam
- the optional dependency now assumes a working Python interpreter on `PATH`
- if future Windows environments have trouble resolving compatible `rasterio` wheels, `requirements-gis.txt` may need a tighter pin or an environment bootstrap note

## Implementation Checklist

- [x] Create and register the focused plan
- [x] Add optional GIS dependency metadata and install wrapper
- [x] Implement GeoTIFF source-manifest preparation tooling
- [x] Add a reproducible raw-raster sample fixture and smoke path
- [x] Validate the end-to-end GeoTIFF-to-landscape-package workflow
- [x] Update docs and handoff text
- [x] Commit a validated checkpoint for the slice

## Documentation Updates

- update `AGENTS.md` current workstream and handoff when the slice starts and lands
- update `README.md` with the optional GIS dependency workflow
- update `docs/landscape_weather_ingest.md` with the GeoTIFF source-manifest contract and smoke path
- update `MODEL_NOTES.md` and `CODEX_HANDOVER.md` to reflect the new raw-raster support and the remaining data-pipeline gaps

