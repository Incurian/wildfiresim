# Wildfire Simulation Engine

`wildfiresim` is a realtime wildfire spread engine built around a tiled raster landscape, active-band signed-distance front tracking, suppression overlays, and transport-agnostic frame export.

The codebase is intentionally performance-first. It aims to improve realism where it materially helps interactive behavior on consumer hardware, while avoiding model paths that are structurally incompatible with realtime simulation over thousands of acres.

## Current Status

The repo now has validated Phase 0, Phase 1, Phase 2, Phase 3, and Phase 4 foundations:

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
- a provider-specific LANDFIRE landscape adapter that accepts direct FBFM40-style fuel rasters and reuses that same GeoTIFF-to-package seam
- a local LANDFIRE bundle autodiscovery workflow for directory or zip inputs that emits the existing LANDFIRE manifest seam before reuse of the same downstream prep path
- an LFPS LANDFIRE remote-download workflow that can submit a live LANDFIRE Product Service job or replay a checked-in LFPS-style archive before reuse of the same downstream prep path
- checked-in ingest fixtures plus dedicated ingest smoke, landscape-prep, GeoTIFF-prep, weather-prep, and LANDFIRE-prep executables/scripts
- a versioned JSON-line messaging protocol over TCP
- an authoritative bridge runtime plus a reference CLI client
- a repo-owned Unreal 5.7 demo client with managed editor-build and headless smoke workflows
- a bounded terrain-aware wind exposure / lee-shelter correction in the core spread path
- active-tile-aware moisture cadence updates with per-cell catch-up and full-grid fallback
- incremental active-tile rebuilds driven by prior active tiles plus explicit ignition hints
- sparse suppression-overlay decay over treated cells instead of whole-domain overlay sweeps
- reusable active-front work lists across CFL selection and front advancement
- the original `wildfire_demo` smoke surface

The simulation still uses lightweight stochastic spotting and other bounded heuristics around the standard catalog. Runtime ingest remains preprocessed-data-first, but the repo now includes optional offline GIS stages for generic raw landscape GeoTIFF reprojection/alignment and broader weather preprocessing through a backward-compatible GeoTIFF entrypoint, explicit raster path/subdataset/band selectors, a local GRIB metadata adapter, and a live-capable NOAA NOMADS GFS downloader, along with provider-specific LANDFIRE adapters for explicit direct-fuel manifests, local bundle autodiscovery, and LFPS remote-download products before the engine loads the final package. The roadmap continues to prioritize the remaining data, integration, performance, and planning surfaces ahead of further fire-physics work.

## First-Time Setup

If you are bringing up the repo on a fresh machine, start with [`docs/guides/first_time_setup.md`](docs/guides/first_time_setup.md) before using the shorter command reference below.

That guide covers:

- prerequisites and shell selection
- the recommended first successful validation chain
- expected success markers for configure, build, test, ingest, protocol, and demo steps
- optional Python GIS and Unreal follow-on setup
- common first-run failure modes

## Build And Validate

Preferred workflow from PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\build_unreal_client.ps1 -ClientConfiguration Development
powershell -ExecutionPolicy Bypass -File scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development
```

Validated workflow from WSL:

```bash
WIN_PWSH="<path-to-windows-pwsh-exe>"
"$WIN_PWSH" -NoLogo -NoProfile -ExecutionPolicy Bypass -File scripts/configure.ps1
"$WIN_PWSH" -NoLogo -NoProfile -ExecutionPolicy Bypass -File scripts/build.ps1 -Configuration Debug
"$WIN_PWSH" -NoLogo -NoProfile -ExecutionPolicy Bypass -File scripts/test.ps1 -Configuration Debug
```

Set `WIN_PWSH` to your Windows PowerShell 7 executable, or to `pwsh.exe` if that command is already available on your WSL `PATH`.

Optional raw-GeoTIFF workflow:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_geotiff.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_geotiff\Debug\ingest_sample\landscape\landscape.manifest
```

Optional LANDFIRE workflow:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire\Debug\ingest_sample\landscape\landscape.manifest
```

Optional LANDFIRE bundle workflow:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_bundle.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_bundle\Debug\ingest_sample\landscape\landscape.manifest
```

Optional LANDFIRE LFPS workflow:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps\Debug\ingest_sample\landscape\landscape.manifest
```

Optional LFPS alias-resolution fixture:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug -SourceManifest data\fixtures\landfire_lfps_sample\landfire_lfps_source_resolved.manifest -DownloadArchive data\fixtures\landfire_lfps_sample\landfire_lfps_download.zip -OutputDir out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample\landscape\landscape.manifest
```

Optional raw-weather GeoTIFF workflow:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_geotiff.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_geotiff\Debug\ingest_sample\weather\weather.manifest
```

Optional raster-weather NetCDF workflow:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_raster.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_raster\Debug\ingest_sample\weather\weather.manifest
```

Optional GRIB weather workflow:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_grib.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_grib\Debug\ingest_sample\weather\weather.manifest
```

Optional GFS/NOMADS weather workflow:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle -UseLiveDownload -OutputDir out\prepared_weather_gfs_nomads_latest_live\Debug\ingest_sample
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads\Debug\ingest_sample\weather\weather.manifest
```

Optional HRRR/NOMADS weather workflow:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle -UseLiveDownload -OutputDir out\prepared_weather_hrrr_nomads_latest_live\Debug\ingest_sample
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_hrrr_nomads\Debug\ingest_sample\weather\weather.manifest
```

Useful benchmark options:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -List
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 3
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases
```

The managed core scripts locate Visual Studio's bundled `cmake.exe` and `ctest.exe`, so they do not require those tools to be on `PATH`. WSL is a validated editing surface for this repo, but the canonical build/test path there still goes through the Windows PowerShell entrypoints shown above so Visual Studio tool discovery stays consistent. `scripts\install_gis_deps.ps1` installs the optional Python GIS dependency set from [`requirements-gis.txt`](requirements-gis.txt) into the active Python environment and verifies that `rasterio` imports cleanly before the raw landscape GeoTIFF, broader raster-weather, GRIB weather, GFS/NOMADS weather, HRRR/NOMADS weather, explicit LANDFIRE manifest, LANDFIRE bundle, or LFPS workflows are used. The Python weather-prep tools now auto-detect rasterio's packaged `gdal_data` directory when `GDAL_DATA` is unset so local GRIB workflows resolve their lookup tables reliably. `scripts\prepare_weather_raster.ps1` validates the explicit path, subdataset, and band selector seam, `scripts\prepare_weather_geotiff.ps1` remains as the compatibility wrapper for the original raw-weather GeoTIFF fixture, `scripts\prepare_weather_grib.ps1` auto-discovers GFS-style GRIB fields and valid times before reusing that same raster-weather seam, `scripts\prepare_weather_gfs_nomads.ps1` supports both explicit-cycle downloads and `-ResolveLatestCycle`, and `scripts\prepare_weather_hrrr_nomads.ps1` now does the same for bounded HRRR CONUS subsets on top of the same GRIB seam. The GFS latest-cycle discovery path resolved the current publish-ready GFS cycle to March 16, 2026 12Z during validation, and the HRRR latest-cycle discovery path resolved the current publish-ready HRRR cycle to March 16, 2026 17Z. `scripts\prepare_landscape_landfire_lfps.ps1` now defaults to the checked-in LFPS-style archive fixture for deterministic local validation, but it can also run the live LFPS submit/status/download path when a source manifest is supplied without `-DownloadArchive`. The hardened LFPS path emits `lfps\lfps_run.json` with resolved layers, job state, download details, and emitted outputs; supports `-ResumeJobId` for continued live polling, `-ReuseExistingArchive` for downstream reruns from a cached archive, and `-SkipHealthCheck` when the caller wants to bypass the default live preflight; and can resolve acronym-based layers through the live LFPS `/api/products` catalog or the checked-in local catalog fixture. The official LFPS `healthCheck` and `products` endpoints were both reachable from WSL on March 16, 2026, and the official historical NOMADS GFS plus HRRR subset downloads used for these weather validations also remained reachable during this session. For Unreal validation, use `-EngineRoot <your-unreal-root>` when the default script location does not match your local install. Repeated benchmark runs now emit a `BENCHMARK_SUMMARY` line and fail if identical repeats disagree on digest, and `-Phases` adds opt-in `BENCHMARK_PHASES` output for hotspot review.

## Fuel Catalog Provenance

The canonical checked-in source table is:

- [`data/fuel/scott_burgan_40_verified.csv`](data/fuel/scott_burgan_40_verified.csv)

Provenance and field-mapping notes live at:

- [`docs/reference/fuel_catalog_provenance.md`](docs/reference/fuel_catalog_provenance.md)

The runtime does not parse the CSV at startup. `src/fuel.cpp` contains the compiled mirror used by the engine, and the test suite verifies that the source-backed runtime fields still match the checked-in dataset.

## Landscape And Weather Ingest

Phase 2 now provides a manifest-driven ingest contract plus ten preparation paths:

- runtime ingest API: [`include/wf/ingest.hpp`](include/wf/ingest.hpp)
- runtime ingest implementation: [`src/ingest.cpp`](src/ingest.cpp)
- scenario-prep API: [`include/wf/scenario_prep.hpp`](include/wf/scenario_prep.hpp)
- scenario-prep implementation: [`src/scenario_prep.cpp`](src/scenario_prep.cpp)
- aligned-raster builder script: [`scripts/prepare_landscape.ps1`](scripts/prepare_landscape.ps1)
- raw-GeoTIFF builder script: [`scripts/prepare_landscape_geotiff.ps1`](scripts/prepare_landscape_geotiff.ps1)
- raw-weather GeoTIFF builder script: [`scripts/prepare_weather_geotiff.ps1`](scripts/prepare_weather_geotiff.ps1)
- raster-weather builder script: [`scripts/prepare_weather_raster.ps1`](scripts/prepare_weather_raster.ps1)
- GRIB weather builder script: [`scripts/prepare_weather_grib.ps1`](scripts/prepare_weather_grib.ps1)
- GFS/NOMADS weather builder script: [`scripts/prepare_weather_gfs_nomads.ps1`](scripts/prepare_weather_gfs_nomads.ps1)
- HRRR/NOMADS weather builder script: [`scripts/prepare_weather_hrrr_nomads.ps1`](scripts/prepare_weather_hrrr_nomads.ps1)
- LANDFIRE builder script: [`scripts/prepare_landscape_landfire.ps1`](scripts/prepare_landscape_landfire.ps1)
- LANDFIRE bundle builder script: [`scripts/prepare_landscape_landfire_bundle.ps1`](scripts/prepare_landscape_landfire_bundle.ps1)
- LANDFIRE LFPS builder script: [`scripts/prepare_landscape_landfire_lfps.ps1`](scripts/prepare_landscape_landfire_lfps.ps1)
- optional GIS dependency installer: [`scripts/install_gis_deps.ps1`](scripts/install_gis_deps.ps1)
- GeoTIFF preprocessing tool: [`tools/prepare_landscape_geotiff.py`](tools/prepare_landscape_geotiff.py)
- weather preprocessing tool: [`tools/prepare_weather_geotiff.py`](tools/prepare_weather_geotiff.py)
- raster-weather preprocessing tool: [`tools/prepare_weather_raster.py`](tools/prepare_weather_raster.py)
- GRIB weather preprocessing tool: [`tools/prepare_weather_grib.py`](tools/prepare_weather_grib.py)
- GFS/NOMADS weather preprocessing tool: [`tools/prepare_weather_gfs_nomads.py`](tools/prepare_weather_gfs_nomads.py)
- HRRR/NOMADS weather preprocessing tool: [`tools/prepare_weather_hrrr_nomads.py`](tools/prepare_weather_hrrr_nomads.py)
- LANDFIRE adapter tool: [`tools/prepare_landscape_landfire.py`](tools/prepare_landscape_landfire.py)
- LANDFIRE bundle autodiscovery tool: [`tools/prepare_landscape_landfire_bundle.py`](tools/prepare_landscape_landfire_bundle.py)
- LANDFIRE LFPS tool: [`tools/prepare_landscape_landfire_lfps.py`](tools/prepare_landscape_landfire_lfps.py)
- contract notes: [`docs/reference/landscape_weather_ingest.md`](docs/reference/landscape_weather_ingest.md)
- checked-in aligned fixture: [`data/fixtures/ingest_sample/`](data/fixtures/ingest_sample)
- checked-in raw GeoTIFF fixture: [`data/fixtures/geotiff_sample/`](data/fixtures/geotiff_sample)
- checked-in raw weather GeoTIFF fixture: [`data/fixtures/weather_geotiff_sample/`](data/fixtures/weather_geotiff_sample)
- checked-in raster-weather fixture: [`data/fixtures/weather_raster_sample/`](data/fixtures/weather_raster_sample)
- checked-in GRIB weather fixture: [`data/fixtures/weather_grib_sample/`](data/fixtures/weather_grib_sample)
- checked-in GFS/NOMADS weather fixture and local listing mirror: [`data/fixtures/weather_gfs_nomads_sample/`](data/fixtures/weather_gfs_nomads_sample)
- checked-in HRRR/NOMADS weather fixture and local listing mirror: [`data/fixtures/weather_hrrr_nomads_sample/`](data/fixtures/weather_hrrr_nomads_sample)
- checked-in LANDFIRE fixture: [`data/fixtures/landfire_sample/`](data/fixtures/landfire_sample)
- checked-in LANDFIRE bundle fixture: [`data/fixtures/landfire_bundle_sample/`](data/fixtures/landfire_bundle_sample)
- checked-in LANDFIRE LFPS fixture: [`data/fixtures/landfire_lfps_sample/`](data/fixtures/landfire_lfps_sample)

The runtime ingest layer is load-time only. It normalizes landscape/weather packages into engine-native `LandscapeStatic` grids and weather keyframes before the simulation loop starts. The preparation builders now support aligned vegetation-class rasters plus an explicit mapping CSV, generic raw GeoTIFF rasters that need reprojection and alignment, provider-specific LANDFIRE manifests that point at direct FBFM40-style fuel rasters and auto-generate the identity mapping needed by the existing package builder, local LANDFIRE bundle directory or zip inputs that autodiscover those same provider rasters and emit the existing LANDFIRE manifest seam, LFPS source manifests that can submit/poll/download a remote LANDFIRE Product Service archive or replay a checked-in LFPS-style archive before emitting that same seam while recording run metadata and optionally resolving layer acronyms through the LFPS catalog, broader raster-weather source manifests that select explicit path, subdataset, and band combinations before emitting the same runtime weather-manifest seam, bounded GRIB weather source manifests that autodiscover local GFS-style weather fields and valid times before emitting that raster-weather seam, GFS/NOMADS source manifests that can either reuse the checked-in GFS subset fixture, resolve the latest publish-ready cycle from the official or fixture-backed directory listings, or download the same bounded GRIB requests live before emitting that GRIB seam, and HRRR/NOMADS source manifests that do the same for bounded HRRR CONUS subsets. Weather input can now arrive either as the original scalar CSV, as a gridded Arc ASCII weather manifest, through the raw-weather GeoTIFF preprocessing path, through the broader raster-weather adapter validated with a checked-in NetCDF fixture, through the GRIB metadata adapter validated with a checked-in GFS subset, through the GFS/NOMADS provider adapter validated with explicit-cycle, fixture-backed latest-cycle, and live latest-cycle paths, or through the HRRR/NOMADS provider adapter validated with those same three paths. The remaining weather gap is broader provider coverage beyond GFS and HRRR rather than another core ingest seam, and live LFPS end-to-end submit validation still depends on a user-owned email address and the external job queue.

## Messaging Bridge

Phase 3 adds the first repo-owned bidirectional protocol layer:

- protocol and message mapping: [`include/wf/protocol.hpp`](include/wf/protocol.hpp), [`src/protocol.cpp`](src/protocol.cpp)
- TCP runtime and bridge host: [`include/wf/net.hpp`](include/wf/net.hpp), [`include/wf/bridge.hpp`](include/wf/bridge.hpp), [`src/net.cpp`](src/net.cpp), [`src/bridge.cpp`](src/bridge.cpp)
- bridge executable: [`tools/wf_bridge_main.cpp`](tools/wf_bridge_main.cpp)
- reference client: [`tools/wf_protocol_client_main.cpp`](tools/wf_protocol_client_main.cpp)
- protocol notes: [`docs/reference/messaging_protocol.md`](docs/reference/messaging_protocol.md)

Protocol v1 uses newline-delimited JSON over TCP with explicit `hello`, `welcome`, `attach`, `ping`, `pong`, `submit_command`, `command_ack`, `protocol_error`, and `frame` flows. Frame delivery is latest-only per attached client so slow consumers do not stall the authoritative sim loop.

## Unreal Client

Phase 4 adds the first repo-owned Unreal demo client:

- project root: [`ue_client/`](ue_client)
- workflow notes: [`docs/reference/unreal_client.md`](docs/reference/unreal_client.md)
- client quickstart: [`ue_client/README.md`](ue_client/README.md)
- managed build script: [`scripts/build_unreal_client.ps1`](scripts/build_unreal_client.ps1)
- managed smoke script: [`scripts/smoke_unreal_client.ps1`](scripts/smoke_unreal_client.ps1)

The validated Phase 4 surface is the editor target plus the headless smoke loop. `scripts\build_unreal_client.ps1` builds the editor target by default, and `scripts\smoke_unreal_client.ps1` proves bridge connect, frame consumption, render update, command acknowledgement, and clean self-exit. Optional standalone game-target builds remain deferred because they are not needed for the minimal demo loop and have shown an Unreal/toolchain-side compiler failure in this local environment.

## License And Release Scope

The repository now includes a top-level MIT [`LICENSE`](LICENSE) for repository-authored source code, scripts, and documentation unless a file or directory says otherwise.

Third-party and separate-license boundaries are intentionally explicit:

- third-party notices and optional-dependency guidance: [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md)
- dependency and telemetry audit: [`docs/reference/dependency_license_and_telemetry_audit.md`](docs/reference/dependency_license_and_telemetry_audit.md)
- Unreal workflow and licensing boundary: [`docs/reference/unreal_client.md`](docs/reference/unreal_client.md)

Important Unreal note:

- the repo-owned source under [`ue_client/`](ue_client/) is part of this repository
- Unreal Engine itself is not included in this repository and is not relicensed by this repository's MIT license
- building or running the Unreal client requires a separate Unreal Engine installation from Epic under Epic's terms
- if you want a clean MIT release bundle, keep Unreal Engine and any Unreal-built packaged client outside that bundle

## Project Layout

- `include/wf/*.hpp`: public engine API, data structures, validation helpers, ingest interfaces, scenario-prep surfaces, and messaging/bridge surfaces
- `src/`: core spread kernel, verified fuel catalog, ingest normalization, scenario preparation, messaging/bridge runtime, geometry, moisture/weather logic, and validation support code
- `examples/demo_main.cpp`: smoke/demo executable
- `tools/`: benchmark runner, ingest smoke executable, landscape package builders, the raw landscape GeoTIFF, raw weather GeoTIFF compatibility, generalized raster-weather, GRIB weather metadata, GFS/NOMADS and HRRR/NOMADS weather download tools, explicit LANDFIRE, LANDFIRE bundle, and LFPS preprocessing tools, bridge/runtime tools, and reusable benchmark scenarios
- `tests/`: repo-owned test harness plus focused unit/integration tests
- `scripts/`: managed configure/build/test/prepare-landscape/install-gis-deps/prepare-landscape-geotiff/prepare-weather-geotiff/prepare-weather-raster/prepare-weather-grib/prepare-weather-gfs-nomads/prepare-landscape-landfire/prepare-landscape-landfire-bundle/prepare-landscape-landfire-lfps/ingest-smoke/protocol-smoke/demo-smoke/benchmark/Unreal entrypoints
- `data/fuel/`: checked-in canonical fuel source tables used for provenance and validation
- `data/fixtures/ingest_sample/`: checked-in aligned ingest inputs for importer validation and smoke coverage
- `data/fixtures/geotiff_sample/`: checked-in raw GeoTIFF inputs for optional GIS-prep smoke coverage
- `data/fixtures/weather_geotiff_sample/`: checked-in raw weather GeoTIFF inputs for optional weather-prep smoke coverage
- `data/fixtures/weather_raster_sample/`: checked-in broader raster-weather inputs for NetCDF-backed weather-prep smoke coverage
- `data/fixtures/weather_grib_sample/`: checked-in GFS GRIB subset inputs for bounded weather-metadata smoke coverage
- `data/fixtures/weather_gfs_nomads_sample/`: checked-in GFS/NOMADS source-manifest inputs for fixture-backed and live-download weather-prep coverage
- `data/fixtures/landfire_sample/`: checked-in provider-style LANDFIRE manifest input for direct-fuel smoke coverage
- `data/fixtures/landfire_bundle_sample/`: checked-in provider-style LANDFIRE bundle archive for autodiscovery smoke coverage
- `data/fixtures/landfire_lfps_sample/`: checked-in provider-style LFPS manifest plus multiband archive for remote-download smoke coverage
- `requirements-gis.txt`: optional Python GIS dependency pinning for the raw landscape GeoTIFF, raster-weather, GRIB weather, GFS/NOMADS weather, HRRR/NOMADS weather, and LANDFIRE workflows
- `LICENSE`: top-level MIT license for repository-authored materials
- `THIRD_PARTY_NOTICES.md`: third-party dependency notices and release-scope boundaries
- `docs/`: onboarding guides, stable reference docs, roadmap/process notes, active plans, and archived slice history
- `ue_client/`: Unreal project, runtime module, and repo-owned demo client code
- `docs/reference/MODEL_NOTES.md`: modeling assumptions, simplifications, and upgrade priorities
- `docs/reference/CODEX_HANDOVER.md`: single-file architecture and source snapshot for continuity
- `AGENTS.md`: repo workflow contract and current handoff

## Module Docs

Each top-level module now carries:

- `README.md`: user-facing navigation and common entrypoints
- `README.dev.md`: developer-facing structure and maintenance notes

Module index:

- [`include/`](include/README.md) and [`include` developer notes](include/README.dev.md)
- [`src/`](src/README.md) and [`src` developer notes](src/README.dev.md)
- [`scripts/`](scripts/README.md) and [`scripts` developer notes](scripts/README.dev.md)
- [`tools/`](tools/README.md) and [`tools` developer notes](tools/README.dev.md)
- [`tests/`](tests/README.md) and [`tests` developer notes](tests/README.dev.md)
- [`examples/`](examples/README.md) and [`examples` developer notes](examples/README.dev.md)
- [`data/`](data/README.md) and [`data` developer notes](data/README.dev.md)
- [`docs/`](docs/README.md) and [`docs` developer notes](docs/README.dev.md)
- [`ue_client/`](ue_client/README.md) and [`ue_client` developer notes](ue_client/README.dev.md)

## Performance Snapshot

Observed locally on March 16, 2026 after the Phase 6 CFL-sampling baseline, the Phase 2 raw-GeoTIFF follow-up, the broader raster-weather follow-up, the GRIB weather metadata follow-up, the GFS/NOMADS weather download plus cycle-discovery follow-ups, the HRRR/NOMADS provider follow-up, the LANDFIRE adapter validation, the LANDFIRE bundle autodiscovery validation, and the LFPS remote-download plus hardening validation:

- raw GeoTIFF prep: `GEOTIFF_SOURCE_READY ... width=4 height=3 cell_size_m=30`
- raw weather GeoTIFF prep: `RASTER_WEATHER_READY ... source_format=wf_geotiff_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
- raster weather prep: `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
- GRIB weather prep: `GRIB_WEATHER_READY ... grib_files=2 frames=2`, `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
- GFS/NOMADS weather prep: `GFS_NOMADS_READY ... download_mode=fixture cycle_selector=explicit cycle_date_utc=20260312 cycle_hour_utc=00 files=2`, `GFS_NOMADS_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260312 cycle_hour_utc=00 files=2`, `GFS_NOMADS_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12 files=2`
- HRRR/NOMADS weather prep: `HRRR_NOMADS_READY ... download_mode=fixture cycle_selector=explicit cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus files=2`, `HRRR_NOMADS_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus files=2`, `HRRR_NOMADS_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=17 domain=conus files=2`
- LANDFIRE source prep: `LANDFIRE_SOURCE_READY ... fuel_ids=9`
- LANDFIRE bundle prep: `LANDFIRE_BUNDLE_READY ... slope_mode=direct_components discovered_layers=7`
- LANDFIRE LFPS prep: `LANDFIRE_LFPS_READY ... download_mode=archive job_id=offline layers=7`
- landscape package prep: `LANDSCAPE_PACKAGE_READY ... width=4 height=3 cell_size_m=30 mapped_cells=11 nodata_cells=1`
- ingest smoke through the emitted raw-GeoTIFF package: `INGEST_SMOKE ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=d90591dcdc092a2c`
- ingest smoke through the emitted raw-weather GeoTIFF manifest: `INGEST_SMOKE ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=81ab3321ce84a3af`
- ingest smoke through the emitted raster-weather manifest: `INGEST_SMOKE ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=81ab3321ce84a3af`
- ingest smoke through the emitted GRIB-weather manifest: `INGEST_SMOKE ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=bc31a3138ee807f7`
- ingest smoke through the emitted GFS/NOMADS weather manifests: `INGEST_SMOKE ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=bc31a3138ee807f7`
- ingest smoke through the emitted HRRR/NOMADS weather manifests: `INGEST_SMOKE ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=bc31a3138ee807f7`
- ingest smoke through the emitted LANDFIRE package: `INGEST_SMOKE ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=d90591dcdc092a2c`
- ingest smoke through the emitted LANDFIRE bundle package: `INGEST_SMOKE ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=d90591dcdc092a2c`
- ingest smoke through the emitted LFPS package: `INGEST_SMOKE ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=d90591dcdc092a2c`
- `small_smoke`: about `935.99 ms`, digest `b1ec98127907602b`
- `interactive_medium`: about `7367.59 ms`, digest `31d4d4945bd00bab`
- `acreage_stress`: about `22141.99 ms`, digest `0026c27f303a717f`

See [`docs/reference/toolchain_and_determinism.md`](docs/reference/toolchain_and_determinism.md) for the fuller validation notes.

## Integration Surface

The engine remains transport-agnostic at the core, and the validated downstream surfaces are now:

- `submit(CommandPayload)` for inbound interventions
- `buildFrameDelta(...)` plus `summary()` for outbound synchronization
- the Phase 3 JSON-line bridge runtime for network transport
- the Phase 4 Unreal client for thin visualization and operator messaging

