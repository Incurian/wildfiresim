# Tooling Module

`tools/` contains the repo-owned executables and Python prep utilities that sit behind the managed scripts.

Most users should start from [`../scripts/`](../scripts), then come here when they need to understand or extend the underlying tool.

Key C++ tools:

- [`wf_benchmark_main.cpp`](wf_benchmark_main.cpp): benchmark runner
- [`wf_ingest_smoke_main.cpp`](wf_ingest_smoke_main.cpp): ingest validation surface
- [`wf_prepare_landscape_main.cpp`](wf_prepare_landscape_main.cpp): aligned-raster landscape package builder
- [`wf_bridge_main.cpp`](wf_bridge_main.cpp): bridge host
- [`wf_protocol_client_main.cpp`](wf_protocol_client_main.cpp): reference client

Key Python prep tools:

- landscape GeoTIFF, custom-bundle, and LANDFIRE adapters
- weather GeoTIFF, raster, GRIB, GFS/NOMADS, and HRRR/NOMADS adapters

Use this module when you need to trace how a managed script produces a package, runs a benchmark, or hosts the protocol bridge.

For build targets, conventions, and extension guidance, see [`README.dev.md`](README.dev.md).
