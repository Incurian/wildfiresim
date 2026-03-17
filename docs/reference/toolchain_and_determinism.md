# Toolchain And Determinism Notes

## Toolchain

- Primary compiler family: MSVC via Visual Studio 2022
- Build system: CMake presets for the core engine and UnrealBuildTool for the UE client
- Managed core commands: `scripts/configure.ps1`, `scripts/build.ps1`, `scripts/test.ps1`, `scripts/prepare_landscape.ps1`, `scripts/install_gis_deps.ps1`, `scripts/prepare_landscape_canonical.ps1`, `scripts/prepare_landscape_custom.ps1`, `scripts/prepare_landscape_geotiff.ps1`, `scripts/prepare_weather_canonical.ps1`, `scripts/prepare_weather_custom.ps1`, `scripts/prepare_weather_geotiff.ps1`, `scripts/prepare_weather_raster.ps1`, `scripts/prepare_weather_grib.ps1`, `scripts/prepare_weather_gfs_nomads.ps1`, `scripts/prepare_weather_hrrr_nomads.ps1`, `scripts/prepare_landscape_landfire.ps1`, `scripts/prepare_landscape_landfire_bundle.ps1`, `scripts/prepare_landscape_landfire_lfps.ps1`, `scripts/ingest_smoke.ps1`, `scripts/protocol_smoke.ps1`, `scripts/smoke_demo.ps1`, `scripts/benchmark.ps1`
- Managed Unreal commands: `scripts/build_unreal_client.ps1`, `scripts/smoke_unreal_client.ps1`
- Language level: C++20 in the core engine, Unreal 5.7 C++ targets for the client

This repo is intentionally MSVC-first so the core simulation workflow stays aligned with the broader Unreal Engine 5.7 toolchain family.

Unreal references:

- pass `-EngineRoot <your-unreal-root>` to the managed Unreal scripts when your local install is not already aligned with the script default
- Unreal workflow notes: [`unreal_client.md`](unreal_client.md)
- Unreal module notes: [`../ue_client/README.md`](../ue_client/README.md)

## Compile Defaults

The Phase 0 bootstrap enables:

- `/W4`
- `/EHsc`
- `/permissive-`
- `/utf-8`
- `/Zc:__cplusplus`
- `/Zc:preprocessor`
- `/fp:precise`

Warnings are treated as errors by default through `WF_WARNINGS_AS_ERRORS`.

Do not enable fast-math-style options in the simulation codepath. The current reproducibility target assumes stable floating-point behavior for the same build, platform, input scenario, and command schedule.

## Runtime Conventions Locked Down In Phase 0

- the tiled raster plus active-band signed-distance architecture remains the realtime baseline
- repo-owned managed scripts locate Visual Studio's bundled `cmake.exe` and `ctest.exe` through `vswhere`
- synthetic fixtures are checked in for smoke, regression, and benchmark coverage
- deterministic state digests exist for fixture-based regression checks
- the benchmark surface is separate from the demo executable
- transport and future client layers still wrap the engine through `submit(...)`, `attachRealtimeSink(...)`, and `buildFrameDelta(...)`

## Validation Flow

From PowerShell:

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
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_bundle.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\build_unreal_client.ps1 -ClientConfiguration Development
powershell -ExecutionPolicy Bypass -File scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development
```

Use the managed entrypoints first. They are the canonical workflow for this repo now.

The optional raster-preparation workflows depend on Python plus `rasterio` from `requirements-gis.txt`. `scripts\install_gis_deps.ps1` installs that dependency set into the active Python environment and verifies the import before `scripts\prepare_landscape_geotiff.ps1`, `scripts\prepare_weather_geotiff.ps1`, `scripts\prepare_weather_raster.ps1`, `scripts\prepare_weather_grib.ps1`, `scripts\prepare_weather_gfs_nomads.ps1`, `scripts\prepare_weather_hrrr_nomads.ps1`, `scripts\prepare_landscape_landfire.ps1`, `scripts\prepare_landscape_landfire_bundle.ps1`, or `scripts\prepare_landscape_landfire_lfps.ps1` is used. The Python weather-prep tools now auto-detect rasterio's packaged `gdal_data` directory when `GDAL_DATA` is unset so local GRIB workflows resolve their lookup tables without extra shell setup.

The raw-weather GeoTIFF compatibility workflow validates the existing runtime weather seam through the generalized raster-weather implementation:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_geotiff.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_geotiff\Debug\ingest_sample\weather\weather.manifest
```

Observed locally on March 16, 2026:

- `RASTER_WEATHER_READY ... source_format=wf_geotiff_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
- emitted-weather ingest smoke digest: `81ab3321ce84a3af`

The broader raster-weather workflow validates the same runtime weather seam through explicit path, subdataset, and band selectors backed by the installed GDAL drivers:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_raster.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_raster\Debug\ingest_sample\weather\weather.manifest
```

Observed locally on March 16, 2026:

- Windows-side rasterio driver probe exposed `GTiff`, `netCDF`, and `GRIB`
- Windows-side NetCDF selector probe opened `NETCDF:"<repo-root>\\out\\netcdf_probe.nc":wind_u` as `netCDF 4 3 2 EPSG:32610`
- `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
- emitted-weather ingest smoke digest: `81ab3321ce84a3af`

The bounded GRIB weather workflow validates the same runtime weather seam through provider-style metadata autodiscovery before reusing the generalized raster-weather path:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_grib.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_raster.ps1 -Configuration Debug -SourceManifest out\prepared_weather_grib\Debug\ingest_sample\generated\weather_raster_source.manifest -OutputDir out\prepared_weather_grib_rerun\Debug\ingest_sample
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_grib\Debug\ingest_sample\weather\weather.manifest
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_grib_rerun\Debug\ingest_sample\weather\weather.manifest
```

Observed locally on March 16, 2026:

- the managed GRIB workflow autodetected rasterio's packaged `gdal_data` directory under `<python-env>\\Lib\\site-packages\\rasterio\\gdal_data`
- `GRIB_WEATHER_READY ... grib_files=2 frames=2`
- `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
- emitted-weather ingest smoke digest: `bc31a3138ee807f7`
- rerun through the generated raster-weather manifest reproduced the same digest: `bc31a3138ee807f7`

The GFS/NOMADS weather workflow validates the provider-download layer on top of the same GRIB seam:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle -UseLiveDownload -OutputDir out\prepared_weather_gfs_nomads_latest_live\Debug\ingest_sample
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads\Debug\ingest_sample\weather\weather.manifest
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_gfs_nomads_latest_live\Debug\ingest_sample\weather\weather.manifest
```

Observed locally on March 16, 2026:

- `GFS_NOMADS_READY ... download_mode=fixture cycle_selector=explicit cycle_date_utc=20260312 cycle_hour_utc=00 files=2`
- `GFS_NOMADS_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260312 cycle_hour_utc=00 files=2`
- `GFS_NOMADS_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12 files=2`
- the fixture-backed latest-cycle metadata recorded `listing_root=<repo-root>\\data\\fixtures\\weather_gfs_nomads_sample\\listings`
- the live latest-cycle metadata recorded `listing_root=https://nomads.ncep.noaa.gov/pub/data/nccf/com/gfs/prod/`
- all emitted weather packages reproduced the same ingest smoke digest: `bc31a3138ee807f7`

The HRRR/NOMADS weather workflow validates a second provider layer on top of that same GRIB seam:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle -UseLiveDownload -OutputDir out\prepared_weather_hrrr_nomads_latest_live\Debug\ingest_sample
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_hrrr_nomads\Debug\ingest_sample\weather\weather.manifest
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather out\prepared_weather_hrrr_nomads_latest_live\Debug\ingest_sample\weather\weather.manifest
```

Observed locally on March 16, 2026:

- `HRRR_NOMADS_READY ... download_mode=fixture cycle_selector=explicit cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus files=2`
- `HRRR_NOMADS_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus files=2`
- `HRRR_NOMADS_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=17 domain=conus files=2`
- the fixture-backed latest-cycle metadata recorded `listing_root=<repo-root>\\data\\fixtures\\weather_hrrr_nomads_sample\\listings`
- the live latest-cycle metadata recorded `listing_root=https://nomads.ncep.noaa.gov/pub/data/nccf/com/hrrr/prod/`
- all emitted weather packages reproduced the same ingest smoke digest: `bc31a3138ee807f7`

The provider-specific LANDFIRE workflow validates the same runtime package seam through a thin adapter layer:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire\Debug\ingest_sample\landscape\landscape.manifest
```

Observed locally on March 16, 2026:

- `LANDFIRE_SOURCE_READY ... fuel_ids=9`
- `GEOTIFF_SOURCE_READY ... width=4 height=3 cell_size_m=30`
- `LANDSCAPE_PACKAGE_READY ... width=4 height=3 cell_size_m=30 mapped_cells=11 nodata_cells=1`
- emitted-package ingest smoke digest: `d90591dcdc092a2c`

The local LANDFIRE bundle workflow validates the same runtime package seam through zip extraction plus filename autodiscovery:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_bundle.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_bundle\Debug\ingest_sample\landscape\landscape.manifest
```

Observed locally on March 16, 2026:

- `LANDFIRE_BUNDLE_READY ... slope_mode=direct_components discovered_layers=7`
- `LANDFIRE_SOURCE_READY ... fuel_ids=9`
- `GEOTIFF_SOURCE_READY ... width=4 height=3 cell_size_m=30`
- `LANDSCAPE_PACKAGE_READY ... width=4 height=3 cell_size_m=30 mapped_cells=11 nodata_cells=1`
- emitted-package ingest smoke digest: `d90591dcdc092a2c`

The LFPS LANDFIRE workflow validates the same runtime package seam through a live-capable downloader plus a deterministic LFPS-style archive fixture:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install_gis_deps.ps1
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug -SourceManifest data\fixtures\landfire_lfps_sample\landfire_lfps_source_resolved.manifest -DownloadArchive data\fixtures\landfire_lfps_sample\landfire_lfps_download.zip -OutputDir out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_landfire_lfps.ps1 -Configuration Debug -SourceManifest data\fixtures\landfire_lfps_sample\landfire_lfps_source_resolved.manifest -DownloadArchive data\fixtures\landfire_lfps_sample\landfire_lfps_download.zip -OutputDir out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample -ReuseExistingArchive
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps\Debug\ingest_sample\landscape\landscape.manifest
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample\landscape\landscape.manifest
```

Observed locally on March 16, 2026:

- live LFPS `healthCheck`: `{"message":"The service is up","success":true}`
- live LFPS `products`: reachable and returned `LFPS_PRODUCTS count=130`
- `LANDFIRE_LFPS_READY ... download_mode=archive job_id=offline layers=7 catalog_source=explicit`
- `LANDFIRE_LFPS_READY ... download_mode=archive job_id=offline layers=7 catalog_source=<repo-root>\\data\\fixtures\\landfire_lfps_sample\\products_catalog.json`
- `LANDFIRE_LFPS_READY ... download_mode=cache job_id=offline layers=7`
- `LANDFIRE_SOURCE_READY ... fuel_ids=9`
- `GEOTIFF_SOURCE_READY ... width=4 height=3 cell_size_m=30`
- `LANDSCAPE_PACKAGE_READY ... width=4 height=3 cell_size_m=30 mapped_cells=11 nodata_cells=1`
- alias-resolution metadata recorded resolved layers under `out\prepared_landscape_landfire_lfps_resolved\Debug\ingest_sample\lfps\lfps_run.json`
- emitted-package ingest smoke digest: `d90591dcdc092a2c`

For repeated local comparisons, prefer the benchmark runner's built-in repeat summary:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 3
```

When `-Repeat` is greater than `1`, `wildfire_benchmark` now emits the usual per-pass `BENCHMARK` lines plus a trailing `BENCHMARK_SUMMARY` line with min/avg/max wall-clock and the shared digest. Repeated deterministic runs now fail fast if the digest drifts across passes.

For hotspot review, phase timing is now available on demand:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 2 -Phases
```

That emits `BENCHMARK_PHASES` lines alongside the normal benchmark output. In the first measured `interactive_medium` sample after this slice, the largest buckets were `advance_front`, `computeStableDt`, and `reinitializePhi`.

Phase 4 intentionally validates the Unreal editor target and the headless smoke path, not a packaged game build. `scripts\build_unreal_client.ps1` builds `WildfireUEClientEditor` by default. `-IncludeGameTarget` is available for explicit standalone experiments, but that path is not required for the minimal Unreal slice and has shown an Unreal/toolchain-side internal compiler failure in this local environment.

`scripts\ingest_smoke.ps1` now accepts either the original scalar weather CSV or a weather manifest path through the same `-Weather` argument, so importer changes can be validated against both scalar and gridded fixtures without adding a second smoke script.

## Benchmark Snapshot

Phase 0 baseline, observed locally on March 15, 2026 in this environment:

- `small_smoke`: about `1269.75 ms`, digest `e52444b0a946b6be`
- `interactive_medium`: about `12552.47 ms`, digest `76c2aa1227d8d647`
- `acreage_stress`: about `28757.31 ms`, digest `eb1bd95634ff4628`

Phase 1 verified-catalog snapshot, observed locally on March 15, 2026 after the Scott/Burgan replacement:

- `small_smoke`: about `1359.56 ms`, digest `14688a2a8bdc2311`
- `interactive_medium`: about `13380.75 ms`, digest `184bc6ccc283ae3e`
- `acreage_stress`: about `32292.70 ms`, digest `ac7189d516a7e267`

Repeated `acreage_stress` samples with the same Phase 1 digest in this environment landed at roughly:

- `31201.30 ms`
- `32176.89 ms`
- `32292.70 ms`

Phase 2 ingest snapshot, observed locally on March 15, 2026 after landing the load-time Arc ASCII and weather CSV importer:

- `scripts\ingest_smoke.ps1 -Configuration Debug`: `INGEST_SMOKE ... sim_time_s=120 ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=3761b7090ced4dcf`
- `small_smoke`: about `1276.92 ms`, digest `14688a2a8bdc2311`
- `interactive_medium`: about `12738.61 ms`, digest `184bc6ccc283ae3e`
- `acreage_stress`: about `30733.62 ms`, digest `ac7189d516a7e267`

Interpretation:

- the verified catalog changes the simulation outcome, so digest changes are expected
- `small_smoke` and `interactive_medium` remain near the old baseline
- `acreage_stress` is still above the old Phase 0 wall-clock baseline because the verified inputs sustain a somewhat larger long-run active footprint in the current runtime
- treat that large-scenario delta as a reviewed Phase 1 residual, not as an unnoticed regression
- the new ingest surface is load-time only, and the synthetic benchmark digests remained identical to the Phase 1 baseline after Phase 2 landed
- the checked-in ingest smoke fixture now provides a repo-owned validation path for importer behavior without requiring external GIS tooling

Phase 3 protocol snapshot, observed locally on March 15, 2026 after landing the bridge runtime and reference client:

- `scripts\protocol_smoke.ps1 -Configuration Debug`: `BRIDGE_READY`, `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `PROTOCOL_CLIENT_SUCCESS`
- `small_smoke`: about `1365.34 ms`, digest `14688a2a8bdc2311`
- `interactive_medium`: about `12977.64 ms`, digest `184bc6ccc283ae3e`
- `acreage_stress`: about `31404.57 ms`, digest `ac7189d516a7e267`

Interpretation:

- the Phase 3 bridge is transport-only, and the synthetic benchmark digests remained identical to the validated Phase 2 baseline
- runtime wall-clock stayed in the same band as the earlier validated baseline
- the repo now has a managed end-to-end protocol smoke path that exercises handshake, attach, ping/pong, command ack, and latest-only frame delivery without Unreal in the loop

Phase 4 Unreal client snapshot, observed locally on March 15, 2026 after landing the minimal repo-owned UE client:

- `scripts\test.ps1 -Configuration Debug`: `1/1 Test #1: wildfire_tests ... Passed`
- `scripts\protocol_smoke.ps1 -Configuration Debug`: `BRIDGE_READY`, `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `PROTOCOL_CLIENT_SUCCESS`
- `scripts\build_unreal_client.ps1 -ClientConfiguration Development`: `WildfireUEClientEditor` build succeeded
- `scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development`: `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `Wildfire connected`, `Wildfire render update`, `Wildfire command ack`, `Wildfire smoke success`
- synthetic benchmark snapshot remains the Phase 3 baseline: `small_smoke` `1365.34 ms`, `interactive_medium` `12977.64 ms`, `acreage_stress` `31404.57 ms`

Interpretation:

- the Unreal client is a thin consumer on top of the authoritative bridge and did not change core-engine benchmark behavior
- the critical Phase 4 success condition is now repeatably validated through the managed smoke script
- the key protocol integration bug was newline-delimited framing: Unreal must emit condensed one-line JSON because the bridge consumes JSON-lines

Phase 5 terrain wind correction snapshot, observed locally on March 15, 2026 after landing the first bounded terrain-aware wind exposure / lee-shelter slice:

- `scripts\test.ps1 -Configuration Debug`: `1/1 Test #1: wildfire_tests ... Passed`
- `scripts\protocol_smoke.ps1 -Configuration Debug`: `BRIDGE_READY`, `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `PROTOCOL_CLIENT_SUCCESS`
- `scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development`: `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `Wildfire connected`, `Wildfire render update`, `Wildfire command ack`, `Wildfire smoke success`
- `small_smoke`: about `1327.17 ms`, digest `700cad20b5fb37c4`
- `interactive_medium`: about `12969.56 ms`, digest `d651a8c404d14c8d`
- `acreage_stress`: about `31757.15 ms`, digest `b84a1b5a219f1bac`

Interpretation:

- the new terrain correction intentionally changes simulation behavior, so digest changes are expected
- wall-clock stayed close to the prior baseline, which is the required outcome for a bounded realtime-focused fidelity upgrade
- the Unreal smoke remained green after the model change, confirming that the authoritative bridge and thin client stayed compatible with the updated spread kernel

Phase 5 active moisture snapshot, observed locally on March 15, 2026 after landing active-tile-aware moisture updates with per-cell catch-up:

- `scripts\test.ps1 -Configuration Debug`: `1/1 Test #1: wildfire_tests ... Passed`
- `scripts\protocol_smoke.ps1 -Configuration Debug`: `BRIDGE_READY`, `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `PROTOCOL_CLIENT_SUCCESS`
- `scripts\build_unreal_client.ps1 -ClientConfiguration Development`: `WildfireUEClientEditor` build succeeded
- `scripts\smoke_unreal_client.ps1 -BridgeConfiguration Debug -ClientConfiguration Development`: `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `Wildfire connected`, `Wildfire render update`, `Wildfire command ack`, `Wildfire smoke success`
- `scripts\smoke_demo.ps1 -Configuration Debug`: `sim_time_s=720`, `active_tiles=21`, `burning_cells=11347`, `burned_cells=2857`, `burned_area_acres=1403.95`, `queued_commands=107`
- `small_smoke`: about `1334.37 ms`, digest `644a9a0066515208`
- `interactive_medium`: about `13051.48 ms`, digest `f9c0b736526503b2`
- `acreage_stress`: about `33926.14 ms`, digest `ad681fb4ebd0e7fb`

Interpretation:

- the moisture slice intentionally changes update scheduling and deferred-cell catch-up behavior, so digest changes are expected
- `small_smoke` and `interactive_medium` remained in the same general wall-clock band as the terrain-slice baseline
- `acreage_stress` moved higher in this Debug snapshot, so the slice should be treated as a correctness-and-locality improvement with a reviewed large-scenario performance residual rather than as a measured large-domain speedup
- the protocol and Unreal smoke paths remained green after the engine scheduling change, confirming that the authoritative bridge and thin UE client stayed compatible with the updated runtime

Phase 6 moisture bookkeeping optimization snapshot, observed locally on March 15, 2026 after replacing duplicate halo-cell accumulation with tile-level deduplication:

- `scripts\test.ps1 -Configuration Debug`: `1/1 Test #1: wildfire_tests ... Passed`
- `small_smoke`: about `1338.37 ms`, digest `644a9a0066515208`
- `interactive_medium`: about `12959.87 ms`, digest `f9c0b736526503b2`
- `acreage_stress`: about `33185.29 ms`, digest `ad681fb4ebd0e7fb`

Interpretation:

- benchmark digests stayed identical to the active-moisture baseline, so the optimization preserved behavior
- `interactive_medium` and `acreage_stress` both moved down, with the largest gain on `acreage_stress`
- the large-scenario residual is smaller than the prior slice but not gone, so further performance work should still treat localized moisture bookkeeping as a measured hotspot rather than a solved problem

Phase 6 spotting calibration scaffold snapshot, observed locally on March 15, 2026 after extracting spotting heuristics into explicit config-driven helper functions:

- `scripts\test.ps1 -Configuration Debug`: `1/1 Test #1: wildfire_tests ... Passed`
- `small_smoke`: about `1332.04 ms`, digest `644a9a0066515208`
- `interactive_medium`: about `13071.29 ms`, digest `f9c0b736526503b2`
- `acreage_stress`: about `33263.02 ms`, digest `ad681fb4ebd0e7fb`

Interpretation:

- benchmark digests stayed identical to the moisture-bookkeeping baseline, so the scaffold preserved default runtime behavior
- wall-clock stayed in the same general band, which is the required outcome for a calibration-surface refactor
- the repo now has direct deterministic coverage for spotting probability, distance, and ignition heuristics, which makes later historical tuning materially safer

Phase 6 incremental active-tile rebuild snapshot, observed locally on March 15, 2026 after replacing the whole-grid active-tile sweep with bounded candidate-tile scanning plus ignition hints:

- `scripts\test.ps1 -Configuration Debug`: `1/1 Test #1: wildfire_tests ... Passed`
- `scripts\smoke_demo.ps1 -Configuration Debug`: `sim_time_s=720`, `active_tiles=21`, `burning_cells=11347`, `burned_cells=2857`, `burned_area_acres=1403.95`, `queued_commands=107`
- `small_smoke`: about `1310.62 ms`, digest `6bfd2f076a01be50`
- `interactive_medium`: about `12659.20 ms`, digest `d47c2039e4d8e966`
- `acreage_stress`: about `31641.15 ms`, digest `5d4ea94371e44223`

Interpretation:

- the slice intentionally changes how the active region is refreshed, so digest changes are expected
- all three benchmark scenarios improved in this local Debug run, with the clearest gain still on `acreage_stress`
- the new regression covers a delayed remote ignition so the bounded rebuild path does not miss far-away fire starts just because the previous active set was local

Phase 6 lazy overlay decay snapshot, observed locally on March 15, 2026 after replacing whole-grid overlay decay sweeps with sparse treated-cell iteration:

- `scripts\test.ps1 -Configuration Debug`: `1/1 Test #1: wildfire_tests ... Passed`
- `scripts\smoke_demo.ps1 -Configuration Debug`: `sim_time_s=720`, `active_tiles=21`, `burning_cells=11347`, `burned_cells=2857`, `burned_area_acres=1403.95`, `queued_commands=107`
- `small_smoke`: about `1281.61 ms`, digest `6bfd2f076a01be50`
- `interactive_medium`: about `12072.23 ms`, digest `d47c2039e4d8e966`
- `acreage_stress`: about `29842.79 ms`, digest `5d4ea94371e44223`

Interpretation:

- benchmark digests stayed identical to the active-tile rebuild baseline, so the sparse overlay path preserved the current runtime behavior
- all three benchmark scenarios improved again, with the largest gain still on `acreage_stress`
- the new regression covers a mixed treated cell where water and retardant decay while a zero-decay barrier remains in place

Phase 6 spread-cost reduction snapshot, observed locally on March 15, 2026 after reusing a prefiltered active-front work list across CFL selection and front advancement:

- `scripts\test.ps1 -Configuration Debug`: `1/1 Test #1: wildfire_tests ... Passed`
- `scripts\smoke_demo.ps1 -Configuration Debug`: `sim_time_s=720`, `active_tiles=21`, `burning_cells=11347`, `burned_cells=2857`, `burned_area_acres=1403.95`, `queued_commands=107`
- `small_smoke`: about `1230.43 ms`, digest `6bfd2f076a01be50`
- `interactive_medium`: about `11376.53 ms`, digest `d47c2039e4d8e966`
- `acreage_stress`: about `28323.07 ms`, digest `5d4ea94371e44223`

Interpretation:

- benchmark digests stayed identical to the sparse overlay baseline, so the active-front work-list reuse preserved runtime behavior
- all three benchmark scenarios improved again, with the largest gain still on `acreage_stress`
- the hot-path win comes from scanning/filtering active tiles and deriving `phi` gradients once per step instead of once in `computeStableDt()` and again in `advanceFront()`

Phase 6 front-work partition snapshot, observed locally on March 15, 2026 after restricting full spread-cost work to near-front or edge-burning cells and using a cheaper interior burn-decay path elsewhere:

- `scripts\test.ps1 -Configuration Debug`: `1/1 Test #1: wildfire_tests ... Passed`
- `scripts\smoke_demo.ps1 -Configuration Debug`: `sim_time_s=720`, `active_tiles=21`, `burning_cells=11317`, `burned_cells=2849`, `burned_area_acres=1400.20`, `queued_commands=107`
- repeated `interactive_medium`: `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=8693.52 wall_ms_avg=8729.49 wall_ms_max=8765.47 digest=440d6ae5947862ef`
- repeated `interactive_medium` phase sample: `build_front_work_ms≈515-516`, `stable_dt_ms≈2556-2569`, `advance_front_ms≈2780-2798`, `reinit_phi_ms≈2206-2244`
- `small_smoke`: about `1102.94 ms`, digest `1497ab527cd79691`
- `interactive_medium`: about `8923.04 ms`, digest `440d6ae5947862ef`
- `acreage_stress`: about `24277.51 ms`, digest `bc061e3e4de1d55e`

Interpretation:

- this slice intentionally changes runtime behavior, so digest and summary changes are expected
- the dominant hotspot costs moved materially in the intended direction, with `interactive_medium` dropping from about `11236.70 ms` average at `ac46dd9` to about `8729.49 ms` average here
- the large-scenario wall-clock also moved down substantially, which makes this the first post-phase-timing hotspot follow-up that clearly earned a landing after the rejected `advanceFront()` and bounded-`reinitializePhi()` experiments

Phase 6 CFL sampling snapshot, observed locally on March 15, 2026 after replacing exhaustive CFL scanning on large spread-work sets with deterministic sampling plus conservative ROS inflation:

- `scripts\test.ps1 -Configuration Debug`: `1/1 Test #1: wildfire_tests ... Passed`
- `scripts\smoke_demo.ps1 -Configuration Debug`: `sim_time_s=720`, `active_tiles=22`, `burning_cells=11300`, `burned_cells=2668`, `burned_area_acres=1380.63`, `queued_commands=117`
- repeated `interactive_medium`: `BENCHMARK_SUMMARY scenario=interactive_medium repeat=2 wall_ms_min=7394.95 wall_ms_avg=7402.20 wall_ms_max=7409.45 digest=31d4d4945bd00bab`
- repeated `interactive_medium` phase sample: `build_front_work_ms≈534-535`, `stable_dt_ms≈1324-1328`, `advance_front_ms≈2822-2838`, `reinit_phi_ms≈2093-2095`
- `small_smoke`: about `935.99 ms`, digest `b1ec98127907602b`
- `interactive_medium`: about `7367.59 ms`, digest `31d4d4945bd00bab`
- `acreage_stress`: about `22141.99 ms`, digest `0026c27f303a717f`

Interpretation:

- this slice intentionally changes runtime behavior, so digest and summary changes are expected
- the `stable_dt` bucket fell sharply, and total runtime improved again on all three benchmark scenarios
- on this local Debug baseline, the combined front-work partition plus CFL sampling work moved `interactive_medium` from about `11236.70 ms` at `ac46dd9` to about `7402.20 ms` here, which is the clearest hotspot win so far in this follow-up cycle

These numbers are a baseline for future phase comparisons, not a cross-machine performance guarantee.

