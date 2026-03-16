# Phase 2 LANDFIRE Landscape Adapter Plan

## Overview

This slice adds a provider-specific LANDFIRE landscape adapter on top of the existing optional GeoTIFF preprocessing seam.

The repo can already turn generic raw GeoTIFF rasters into aligned Arc ASCII intermediates and then emit a standard runtime landscape package. The next bounded gap is the provider-specific step above that seam: accepting LANDFIRE-style fuel, terrain, and canopy rasters without forcing users to hand-author the generic `wf_geotiff_landscape_source_v1` manifest or an identity mapping CSV when the source raster already contains FBFM40-style fuel IDs.

## Scope

Included:

- add a LANDFIRE-specific source-manifest format that names provider-style landscape layers directly
- add a repo-owned Python adapter that converts the LANDFIRE source manifest into the existing generic GeoTIFF source-manifest shape
- auto-generate an identity `source_id -> fuel_model_id` mapping CSV from the provider fuel raster so the existing landscape-package builder can stay unchanged
- add a managed PowerShell wrapper for the LANDFIRE preparation path
- add a reproducible checked-in sample manifest fixture and document the smoke path
- update handoff and workflow docs to record the new provider-specific adapter

Deferred:

- remote LANDFIRE download automation or service integration
- raw weather-product preprocessing
- provider-specific archive autodiscovery beyond the explicit manifest fields for this slice
- broad Python unit-test infrastructure beyond the existing managed smoke workflow

Excluded:

- runtime solver changes
- new GIS dependencies beyond the existing optional `rasterio` toolchain
- direct GDAL/C++ integration
- further fire-physics work

## Design Decisions And Rationale

- Keep the runtime seam unchanged. The engine still ingests the same standard landscape manifest package after offline preparation.
- Keep provider logic above the generic GeoTIFF tool. The new adapter should emit a generated `wf_geotiff_landscape_source_v1` manifest and reuse the existing preprocessing and C++ package builder rather than duplicating raster reprojection or package emission logic.
- Treat LANDFIRE FBFM40-style fuel rasters as provider source IDs and auto-generate an identity mapping CSV. This avoids a redundant manual mapping file when the provider raster already carries runtime-compatible fuel IDs.
- Encode provider unit conventions in the LANDFIRE manifest fields so users do not need to restate the existing scale factors for canopy cover percent, canopy base height decimeters, canopy bulk density grams per cubic meter, or slope components in permille.
- Keep the first slice manifest-driven. Explicit raster paths are easier to validate and diff than filename autodiscovery, while still removing the repetitive generic-manifest boilerplate.

## Implementation Details

Touched surfaces:

- `tools/prepare_landscape_landfire.py`: LANDFIRE source-manifest parsing plus generated generic-manifest and identity-mapping emission
- `scripts/prepare_landscape_landfire.ps1`: managed end-to-end wrapper for the provider-specific workflow
- `data/fixtures/landfire_sample/`: reproducible LANDFIRE-style source manifest fixture
- `README.md`, `docs/landscape_weather_ingest.md`, `docs/toolchain_and_determinism.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `AGENTS.md`: workflow and handoff updates

LANDFIRE source-manifest responsibilities:

- point to the target grid and provider-style fuel/topography/canopy rasters
- accept slope either as direct provider-style component rasters or via `derive_slope_from_elevation=true`
- auto-apply the existing canopy and slope scales based on the provider-specific field names
- emit a generated generic GeoTIFF source manifest plus identity mapping CSV for the existing GeoTIFF and landscape-package tools

## Testing Strategy

- run the existing managed configure/build/test workflow if the toolchain outputs are stale
- run `scripts\install_gis_deps.ps1`
- run the new `scripts\prepare_landscape_landfire.ps1 -Configuration Debug` against the checked-in LANDFIRE-style sample manifest
- run `scripts\ingest_smoke.ps1 -Configuration Debug -Manifest <emitted-landscape-manifest>`
- compare the emitted-package ingest smoke digest against the checked-in direct-ingest fixture digest

## Current Status

- completed and validated locally on March 16, 2026

## Validation Evidence

Managed commands run successfully:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire\Debug\ingest_sample\landscape\landscape.manifest
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest data\fixtures\ingest_sample\landscape_direct.manifest
```

Observed outputs:

- `GIS_DEPS_READY rasterio=1.4.4`
- `LANDFIRE_SOURCE_READY ... fuel_ids=9`
- `GEOTIFF_SOURCE_READY ... width=4 height=3 cell_size_m=30`
- `LANDSCAPE_PACKAGE_READY ... width=4 height=3 cell_size_m=30 mapped_cells=11 nodata_cells=1`
- emitted-package ingest smoke digest: `d90591dcdc092a2c`
- direct-fixture ingest smoke digest: `d90591dcdc092a2c`

The LANDFIRE adapter therefore reproduces the checked-in direct-ingest fixture after identity mapping plus the existing GeoTIFF preprocessing and landscape-package emission steps.

## Risks Or Open Questions

- real LANDFIRE bundles may arrive with filename or packaging variations beyond the explicit manifest-driven shape in this slice
- if later provider bundles use rasters that do not already encode FBFM40 IDs, this adapter will need either a provider mapping table or a second translation mode
- raw weather-product preprocessing remains a separate follow-up on the same offline seam

## Implementation Checklist

- [x] Create and register the focused plan
- [x] Implement the LANDFIRE manifest adapter tool
- [x] Add the managed LANDFIRE preparation script and checked-in sample fixture
- [x] Validate the end-to-end LANDFIRE-to-landscape-package workflow
- [x] Update docs and handoff text
- [ ] Commit a validated checkpoint for the slice

## Documentation Updates

- update `AGENTS.md` current workstream and handoff when the slice starts and lands
- update `README.md` with the new LANDFIRE preparation workflow
- update `docs/landscape_weather_ingest.md` with the LANDFIRE source-manifest contract and smoke path
- update `docs/toolchain_and_determinism.md` with the managed validation command
- update `MODEL_NOTES.md` and `CODEX_HANDOVER.md` to reflect the new provider-specific adapter and the remaining raw-weather/download gaps
