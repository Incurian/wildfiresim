# Phase 2 Weather Raster Operational Adapter Plan

## Overview

This slice extends the existing raw-weather preprocessing seam from single-band GeoTIFF frames to broader raster weather products without changing runtime ingest.

The runtime already accepts `wf_weather_manifest_v1` plus aligned Arc ASCII keyframes, and the repo already has a raw-weather GeoTIFF preprocessor. The remaining near-term gap is broader operational weather support on top of that seam: handle rasterio-readable multi-band and subdataset-backed products such as NetCDF and GRIB while still emitting the same runtime manifest format.

## Scope

Included:

- add a broader raster-weather source-manifest format that supports explicit path, subdataset, and band selectors per weather field
- generalize the existing raw-weather preprocessing tool so it can load both the existing GeoTIFF format and the new raster-weather format through one implementation path
- add a managed PowerShell wrapper for the broader raster-weather workflow while keeping the existing GeoTIFF workflow intact
- add a checked-in NetCDF weather fixture that reproduces the existing gridded-weather ingest digest through the new raster-weather seam
- update workflow, ingest-contract, and handoff docs so weather becomes the active data-pipeline follow-up

Deferred:

- remote weather download or service integration
- automatic time parsing or variable autodiscovery from GRIB or NetCDF metadata
- provider-specific unit inference beyond the existing explicit manifest scale factors
- non-raster operational weather formats

Excluded:

- runtime solver changes
- direct runtime parsing of NetCDF, GRIB, or any GIS-heavy weather source
- live weather streaming or hot reload

## Design Decisions And Rationale

- Keep runtime weather ingest unchanged. The engine should still only load `wf_weather_manifest_v1` plus aligned Arc ASCII rasters.
- Generalize the current weather preprocessing logic instead of creating a second runtime-side weather contract.
- Use explicit path, subdataset, and band selectors in the source frame table instead of product-specific autodiscovery. This keeps the first broader operational slice deterministic and easy to inspect.
- Validate the new seam with a checked-in NetCDF fixture because that product shape exercises both subdataset and band selection while remaining deterministic and repo-local.
- Keep the new raster-weather path generic enough that GRIB support falls out of the same rasterio-backed selector model even if the checked-in fixture is NetCDF first.

## Implementation Details

- `tools/prepare_weather_raster.py`: generic rasterio-backed weather preprocessing for both the existing GeoTIFF manifest and the new raster-weather manifest
- `tools/prepare_weather_geotiff.py`: compatibility shim that preserves the old entrypoint on top of the generalized implementation
- `scripts/prepare_weather_raster.ps1`: managed wrapper for the broader raster-weather workflow
- `scripts/prepare_weather_geotiff.ps1`: continue to support the original raw-weather GeoTIFF fixture and wrapper path
- `data/fixtures/weather_raster_sample/`: checked-in raster-weather source manifest, frame table, and deterministic NetCDF sample
- `README.md`, `docs/landscape_weather_ingest.md`, `docs/toolchain_and_determinism.md`, `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, `AGENTS.md`: record the new workflow and update the next remaining gap

Raster-weather source-manifest responsibilities:

- define the output grid through a raster path plus optional subdataset and band selector
- point to a raster-weather frame table that names path, subdataset, and band selectors for `wind_u_mps`, `wind_v_mps`, `temp_c`, `rh_pct`, and `precip_mmph`
- preserve the existing explicit scale factors so provider-specific unit conversion still lives in the manifest rather than in the source raster values

Generated output responsibilities:

- emit aligned Arc ASCII rasters for every weather field in every frame
- emit a generated `wf_weather_manifest_v1`
- emit a generated runtime-style frames CSV that points at the aligned Arc ASCII rasters
- reject aligned outputs that still contain nodata or violate the runtime `rh_pct` and `precip_mmph` bounds after scaling

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_geotiff.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_raster.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_geotiff\Debug\ingest_sample\weather\weather.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_raster\Debug\ingest_sample\weather\weather.manifest`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather data\fixtures\ingest_sample\weather_gridded.manifest`
- compare the emitted-weather ingest smoke digests against the checked-in gridded-weather fixture digest

## Current Status

- this slice is complete and validated locally

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Implement the generalized raster-weather preprocessing tool
- [x] Add the managed wrapper and checked-in NetCDF weather fixture
- [x] Validate both the backward-compatible GeoTIFF path and the new raster-weather path
- [x] Update the repo docs and current handoff
- [x] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `README.md` with the broader raster-weather workflow
- update `docs/landscape_weather_ingest.md` with the new raster-weather manifest and selector contract
- update `docs/toolchain_and_determinism.md` with the new managed validation path
- update `MODEL_NOTES.md`, `CODEX_HANDOVER.md`, `docs/wildfire_sim_development_plan.md`, and `AGENTS.md` so the weather roadmap and remaining gaps stay accurate

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1`: `GIS_DEPS_READY rasterio=1.4.4`
- Windows-side rasterio driver probe exposed `GTiff`, `netCDF`, and `GRIB`
- Windows-side NetCDF selector probe opened `NETCDF:"E:\wildfiresim\out\netcdf_probe.nc":wind_u` as `netCDF 4 3 2 EPSG:32610`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_geotiff.ps1 -Configuration Debug`: `RASTER_WEATHER_READY ... source_format=wf_geotiff_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
- `powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_raster.ps1 -Configuration Debug`: `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_geotiff\Debug\ingest_sample\weather\weather.manifest`: `digest=81ab3321ce84a3af`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_raster\Debug\ingest_sample\weather\weather.manifest`: `digest=81ab3321ce84a3af`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather data\fixtures\ingest_sample\weather_gridded.manifest`: `digest=81ab3321ce84a3af`
