# Tooling Developer Notes

`tools/` is split between C++ executables built by CMake and optional Python preprocessing utilities used by the managed data-prep workflows.

## C++ Targets

Built through [`../CMakeLists.txt`](../CMakeLists.txt):

- `wildfire_benchmark`
- `wildfire_ingest_smoke`
- `wildfire_prepare_landscape`
- `wildfire_bridge`
- `wildfire_protocol_client`

Shared support code lives in:

- [`wf_benchmark_scenarios.cpp`](wf_benchmark_scenarios.cpp)
- [`wf_benchmark_scenarios.hpp`](wf_benchmark_scenarios.hpp)

## Python Prep Utilities

These are offline-only helpers for turning raw or provider-specific inputs into the runtime ingest seams. They should:

- stay deterministic for checked-in fixtures
- reuse the existing package or manifest seams instead of inventing new runtime loaders
- emit machine-readable summary lines and intermediate metadata where useful

## Editing Guidance

- Keep C++ tools thin wrappers over public engine surfaces.
- Keep provider-specific ingestion logic in Python preprocessing, not in the runtime engine.
- If a prep tool adds a new manifest format, document it in [`../docs/reference/landscape_weather_ingest.md`](../docs/reference/landscape_weather_ingest.md).

## Typical Validation

- run the corresponding managed script in [`../scripts/`](../scripts)
- confirm the emitted package or manifest passes `scripts\\ingest_smoke.ps1`
- capture digest or summary-line evidence in the focused plan
