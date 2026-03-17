# Project Snapshot

`project_snapshot.md` preserves the detailed technical and validation-oriented material that used to live in the root `README.md`.

Use it when you want the repo's current validated surfaces, deeper workflow inventory, module map, and recent local performance snapshot without overloading the GitHub front page.

## Current Validated Surface

The repo currently includes:

- managed Visual Studio 2022 / CMake workflow scripts
- CTest-backed repo-owned tests
- synthetic fixture builders for regression and benchmark coverage
- benchmark runner with named scenarios and state digests
- Windows CI for configure/build/test
- a checked-in Scott/Burgan source table with provenance notes and runtime/catalog consistency tests
- a bounded load-time ingest path for aligned Arc ASCII landscape layers and scalar weather CSV timelines
- gridded weather ingest for preprocessed Arc ASCII keyframes via a repo-owned weather manifest
- an offline vegetation-scenario package builder that maps source vegetation classes into runtime fuel IDs and emits a standard landscape manifest package
- an optional rasterio-backed GeoTIFF preprocessing path that reprojects and aligns raw rasters into the existing landscape-package seam
- an optional rasterio-backed weather preprocessing path that supports the original raw-weather GeoTIFF contract, a broader raster-weather selector contract, and a bounded GRIB metadata adapter for local GFS-style products into the existing weather-manifest seam
- provider-specific LANDFIRE adapters for direct fuel rasters, local bundle autodiscovery, and LFPS archive or live-service preparation
- checked-in ingest fixtures plus dedicated ingest smoke, landscape-prep, GeoTIFF-prep, weather-prep, and LANDFIRE-prep executables and scripts
- a versioned JSON-line messaging protocol over TCP
- an authoritative bridge runtime plus a reference CLI client
- a repo-owned Unreal 5.7 demo client with managed editor-build and headless smoke workflows
- bounded terrain-aware wind exposure and lee-shelter correction in the core spread path
- active-tile-aware moisture cadence updates with per-cell catch-up and full-grid fallback
- incremental active-tile rebuilds driven by prior active tiles plus explicit ignition hints
- sparse suppression-overlay decay over treated cells instead of whole-domain overlay sweeps
- reusable active-front work lists across CFL selection and front advancement
- the original `wildfire_demo` smoke surface

Current known gaps:

- broader weather-provider coverage beyond the current GFS and HRRR seams
- fully live LFPS end-to-end submit smoke with a user-owned email and the external queue
- packaged Unreal validation beyond the editor-target and headless smoke path
- historical calibration and case-study regression work

The next recorded Unreal-facing product direction after the current thin-client `v1` loop is the shared ingest-to-Unreal world pipeline in [`../roadmap/v2_unreal_world_pipeline.md`](../roadmap/v2_unreal_world_pipeline.md), now backed by a detailed phased implementation program.

## Workflow And Validation Entry Points

Primary setup and bring-up:

- first-time onboarding: [`../guides/first_time_setup.md`](../guides/first_time_setup.md)
- managed scripts: [`../../scripts/README.md`](../../scripts/README.md)
- toolchain and validation notes: [`toolchain_and_determinism.md`](toolchain_and_determinism.md)

Canonical core validation chain:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug
```

Validated WSL pattern:

```bash
WIN_PWSH="<path-to-windows-pwsh-exe>"
"$WIN_PWSH" -NoLogo -NoProfile -ExecutionPolicy Bypass -File scripts/configure.ps1
"$WIN_PWSH" -NoLogo -NoProfile -ExecutionPolicy Bypass -File scripts/build.ps1 -Configuration Debug
"$WIN_PWSH" -NoLogo -NoProfile -ExecutionPolicy Bypass -File scripts/test.ps1 -Configuration Debug
```

Optional workflow families:

- landscape prep: `prepare_landscape.ps1`, `prepare_landscape_geotiff.ps1`, `prepare_landscape_landfire.ps1`, `prepare_landscape_landfire_bundle.ps1`, `prepare_landscape_landfire_lfps.ps1`
- weather prep: `prepare_weather_geotiff.ps1`, `prepare_weather_raster.ps1`, `prepare_weather_grib.ps1`, `prepare_weather_gfs_nomads.ps1`, `prepare_weather_hrrr_nomads.ps1`
- Unreal: `build_unreal_client.ps1`, `smoke_unreal_client.ps1`

## Data And Integration Surfaces

Reference docs:

- ingest contracts: [`landscape_weather_ingest.md`](landscape_weather_ingest.md)
- protocol contract: [`messaging_protocol.md`](messaging_protocol.md)
- Unreal workflow: [`unreal_client.md`](unreal_client.md)
- fuel provenance: [`fuel_catalog_provenance.md`](fuel_catalog_provenance.md)

Validated downstream surfaces:

- `submit(CommandPayload)` for inbound interventions
- `buildFrameDelta(...)` plus `summary()` for outbound synchronization
- the Phase 3 JSON-line bridge runtime for network transport
- the Phase 4 Unreal client for thin visualization and operator messaging

## Project Layout

- `include/wf/*.hpp`: public engine API, data structures, validation helpers, ingest interfaces, scenario-prep surfaces, and messaging and bridge surfaces
- `src/`: core spread kernel, verified fuel catalog, ingest normalization, scenario preparation, messaging and bridge runtime, geometry, moisture and weather logic, and validation support code
- `examples/demo_main.cpp`: smoke and demo executable
- `tools/`: benchmark runner, ingest smoke executable, landscape and weather prep tools, LANDFIRE prep tools, bridge/runtime tools, and reusable benchmark scenarios
- `tests/`: repo-owned test harness plus focused unit and integration tests
- `scripts/`: managed configure, build, test, ingest, protocol, benchmark, data-prep, and Unreal entrypoints
- `data/fuel/`: checked-in canonical fuel source tables used for provenance and validation
- `data/fixtures/`: aligned ingest, raw-raster, weather, LANDFIRE, LFPS, and bundle sample fixtures
- `docs/`: guides, stable references, roadmap/process notes, active plans, and archived slice history
- `ue_client/`: Unreal project, runtime module, and repo-owned demo client code

## Recent Local Snapshot

Observed locally on March 16, 2026 after the Phase 6 CFL-sampling baseline and the full Phase 2 data-pipeline expansion:

- raw landscape GeoTIFF prep reproduced ingest digest `d90591dcdc092a2c`
- raw weather GeoTIFF prep reproduced ingest digest `81ab3321ce84a3af`
- raster-weather prep reproduced ingest digest `81ab3321ce84a3af`
- GRIB weather prep reproduced ingest digest `bc31a3138ee807f7`
- GFS/NOMADS and HRRR/NOMADS provider flows reproduced ingest digest `bc31a3138ee807f7`
- LANDFIRE, bundle autodiscovery, and LFPS prep flows reproduced ingest digest `d90591dcdc092a2c`
- benchmark snapshot:
  - `small_smoke`: about `935.99 ms`, digest `b1ec98127907602b`
  - `interactive_medium`: about `7367.59 ms`, digest `31d4d4945bd00bab`
  - `acreage_stress`: about `22141.99 ms`, digest `0026c27f303a717f`

For the fuller validation narrative and command-level notes, see [`toolchain_and_determinism.md`](toolchain_and_determinism.md).
