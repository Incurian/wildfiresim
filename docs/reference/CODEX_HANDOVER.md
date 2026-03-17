# Codex handover: realtime wildfire simulation with upgraded accuracy

This file is the single-file handoff for continued development.

It contains:
- architecture summary
- model/physics summary
- build and validation notes
- next-step roadmap
- full source listings for the current project

## Current state

This repo now has the first closed-loop interactive baseline for the realtime wildfire path:
- tiled raster landscape
- active-band signed-distance front tracking
- runtime suppression overlays
- transport-agnostic core engine seams
- load-time landscape/weather ingest for preprocessed inputs, offline vegetation-scenario package preparation, optional rasterio-backed landscape GeoTIFF preprocessing, optional rasterio-backed weather preprocessing through the raw-weather GeoTIFF compatibility path, a broader raster-weather selector contract, a bounded GRIB metadata adapter, and live-capable GFS/NOMADS plus HRRR/NOMADS weather downloaders with latest-cycle discovery into the same runtime weather-manifest seam, a provider-specific LANDFIRE direct-fuel adapter, local LANDFIRE bundle autodiscovery, and operationally hardened LFPS remote-download automation into the same runtime package seam
- gridded Arc ASCII weather-keyframe ingest through a repo-owned weather manifest
- a versioned JSON-line bridge protocol plus authoritative bridge runtime and reference client
- a repo-owned Unreal 5.7 demo client with managed editor-build and headless smoke validation
- a bounded terrain-aware wind exposure / lee-shelter correction in the core spread path
- active-tile-aware moisture cadence updates with per-cell catch-up and full-grid fallback
- bounded active-tile rebuilds seeded from the prior active set plus explicit ignition hints
- sparse treated-cell suppression-overlay decay instead of whole-domain overlay sweeps
- reusable active-front work lists across CFL selection and front advancement

Accuracy was upgraded where it still fits realtime interaction on consumer hardware:
- verified Scott/Burgan-backed fuel catalog coverage across grass, grass-shrub, shrub, timber-understory, timber-litter, slash, and standard nonburnable IDs
- dead/live fuel moisture fields with timelag relaxation and rain wetting
- active-tile-aware moisture maintenance for localized fire activity
- dynamic herbaceous curing into the dead pool
- canopy-aware wind adjustment
- terrain-aware wind exposure / lee-shelter correction
- point-source acceleration
- crown fire linkage
- event-based spotting
- manifest-driven Arc ASCII landscape ingest, scalar weather CSV loading, vegetation-class-to-package preprocessing, optional raw landscape GeoTIFF reprojection/alignment, broader raster-weather preprocessing through explicit path/subdataset/band selectors plus bounded GRIB metadata autodiscovery and GFS/NOMADS plus HRRR/NOMADS download plus latest-cycle discovery automation, a provider-specific LANDFIRE manifest adapter, local LANDFIRE bundle autodiscovery, and LFPS remote-download preparation with catalog resolution plus metadata persistence before package emission

## Important truths for the next developer

This is materially better than the old heuristic, but it is still an operational hybrid:
- the runtime now uses a checked-in Scott/Burgan source table plus provenance notes; see `data/fuel/scott_burgan_40_verified.csv` and `docs/reference/fuel_catalog_provenance.md`
- the runtime now also has a bounded ingest contract for preprocessed landscapes and weather, plus an offline vegetation-package builder for aligned Arc ASCII source rasters; see `include/wf/ingest.hpp`, `src/ingest.cpp`, `include/wf/scenario_prep.hpp`, `src/scenario_prep.cpp`, `tools/wf_prepare_landscape_main.cpp`, and `docs/reference/landscape_weather_ingest.md`
- weather ingest now supports both scalar CSV timelines and gridded Arc ASCII weather manifests through the same normalized `WeatherTimeline` seam
- the repo now has a real bidirectional protocol and bridge runtime; see `include/wf/protocol.hpp`, `src/protocol.cpp`, `include/wf/bridge.hpp`, `src/bridge.cpp`, and `docs/reference/messaging_protocol.md`
- the repo now has a thin Unreal client that consumes the existing bridge contract rather than creating a second simulation authority; see `ue_client/` and `docs/reference/unreal_client.md`
- several runtime fuel fields remain explicit project heuristics because the current engine needs more than the standard catalog provides
- spotting is stochastic and intentionally lightweight
- moisture is still a fast timelag model, not a full Nelson-style moisture solver, even though runtime updates are now localized around the active region with per-cell catch-up
- ingest is load-time only and still normalizes aligned Arc ASCII packages at runtime, but the repo now also includes optional offline rasterio-based landscape GeoTIFF, raw-weather GeoTIFF compatibility, broader raster-weather, bounded GRIB metadata autodiscovery, live-capable GFS/NOMADS plus HRRR/NOMADS download automation with latest-cycle discovery, explicit LANDFIRE, LANDFIRE bundle, and LFPS adapters that reproject, align, autodiscover, download, resolve catalog layers, persist run metadata, and package raw/provider inputs into the same runtime seams; live end-to-end LFPS validation is still partially external because it depends on a user-owned email address and the service job queue
- the validated Unreal surface is the editor target plus the headless smoke loop; packaged game-target validation remains deferred
- there is no coupled atmosphere/plume model
- legacy fuel ID `0` is still a repo-local alias that maps to `99 / NB9` behavior for existing fixtures

## Recommended next work, in order

1. Extend the weather data pipeline only where it still preserves the runtime ingest seam, starting from broader provider coverage beyond the current raster-weather, GRIB, GFS/NOMADS, and HRRR/NOMADS adapters.
2. Close the remaining live LFPS end-to-end submit/poll/download smoke when a user-owned email address is available for that external service path.
3. Continue performance review only where repeated benchmark evidence clearly earns another landing.
4. Add optional ensemble or alternate planning backends after the realtime path is trustworthy.
5. Defer additional fire-physics changes until after the above, starting with perimeter/ignition handling, suppression tuning, or cleanup of remaining heuristic extension fields.

## Build

Preferred workflow in this repo now:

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
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_gfs_nomads.ps1 -Configuration Debug -ResolveLatestCycle
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_hrrr_nomads.ps1 -Configuration Debug -ResolveLatestCycle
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

OpenMP support remains opt-in in CMake because it slowed the demo in this environment when enabled by default.

## Validation snapshot

Observed locally on March 16, 2026 after the Phase 6 CFL-sampling baseline, the raw-GeoTIFF ingest follow-up, the broader raster-weather follow-up, the GRIB weather metadata follow-up, the GFS/NOMADS weather download plus cycle-discovery follow-ups, the HRRR/NOMADS provider follow-up, the LANDFIRE adapter validation, the LANDFIRE bundle autodiscovery validation, and the LFPS remote-download plus hardening follow-up:
- protocol smoke:
  - `BRIDGE_READY`
  - `BRIDGE_SESSION_ACCEPTED`
  - `BRIDGE_COMMAND_ACCEPTED`
  - `PROTOCOL_CLIENT_SUCCESS`
- Unreal smoke:
  - `BRIDGE_SESSION_ACCEPTED`
  - `BRIDGE_COMMAND_ACCEPTED`
  - `Wildfire connected`
  - `Wildfire render update`
  - `Wildfire command ack`
  - `Wildfire smoke success`
- raw GeoTIFF prep:
  - `GEOTIFF_SOURCE_READY ... width=4 height=3 cell_size_m=30`
- raw weather GeoTIFF prep:
  - `RASTER_WEATHER_READY ... source_format=wf_geotiff_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
- raster weather prep:
  - `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
- GRIB weather prep:
  - `GRIB_WEATHER_READY ... grib_files=2 frames=2`
  - `RASTER_WEATHER_READY ... source_format=wf_raster_weather_source_v1 frames=2 width=4 height=3 cell_size_m=30`
- GFS/NOMADS weather prep:
  - `GFS_NOMADS_READY ... download_mode=fixture cycle_selector=explicit cycle_date_utc=20260312 cycle_hour_utc=00 files=2`
  - `GFS_NOMADS_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260312 cycle_hour_utc=00 files=2`
  - `GFS_NOMADS_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12 files=2`
- HRRR/NOMADS weather prep:
  - `HRRR_NOMADS_READY ... download_mode=fixture cycle_selector=explicit cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus files=2`
  - `HRRR_NOMADS_READY ... download_mode=fixture cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=12 domain=conus files=2`
  - `HRRR_NOMADS_READY ... download_mode=live cycle_selector=latest_available cycle_date_utc=20260316 cycle_hour_utc=17 domain=conus files=2`
- LANDFIRE source prep:
  - `LANDFIRE_SOURCE_READY ... fuel_ids=9`
- LANDFIRE bundle prep:
  - `LANDFIRE_BUNDLE_READY ... slope_mode=direct_components discovered_layers=7`
- LANDFIRE LFPS prep:
  - live LFPS `healthCheck`: `{"message":"The service is up","success":true}`
  - live LFPS `products`: reachable and returned `LFPS_PRODUCTS count=130`
  - `LANDFIRE_LFPS_READY ... download_mode=archive job_id=offline layers=7 catalog_source=explicit`
  - `LANDFIRE_LFPS_READY ... download_mode=archive job_id=offline layers=7 catalog_source=E:\wildfiresim\data\fixtures\landfire_lfps_sample\products_catalog.json`
  - `LANDFIRE_LFPS_READY ... download_mode=cache job_id=offline layers=7`
- landscape package prep:
  - `LANDSCAPE_PACKAGE_READY ... width=4 height=3 cell_size_m=30 mapped_cells=11 nodata_cells=1`
- ingest smoke:
  - `INGEST_SMOKE ... sim_time_s=120 ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=d90591dcdc092a2c`
  - `INGEST_SMOKE ... sim_time_s=120 ... burning_cells=7 burned_cells=1 burned_area_acres=1.77916 digest=81ab3321ce84a3af`
  - the emitted landscape package produced the same ingest smoke digest as the checked-in direct landscape fixture
- smoke demo summary at `720 s`:
  - active tiles: `22`
  - burning cells: `11,300`
  - burned cells: `2,668`
  - burned area: about `1380.63 acres`
  - active fireline length: about `34,600 m`
  - queued commands: `117`
- benchmark snapshot:
  - `small_smoke`: about `935.99 ms`, digest `b1ec98127907602b`
  - `interactive_medium`: about `7367.59 ms`, digest `31d4d4945bd00bab`
  - `acreage_stress`: about `22141.99 ms`, digest `0026c27f303a717f`
- the raw-GeoTIFF preparation path reproduced the same ingest smoke digest as the checked-in direct landscape fixture after reprojection/alignment and package emission
- the raw-weather GeoTIFF compatibility path reproduced the checked-in gridded-weather ingest smoke digest after reprojection/alignment and weather-manifest emission
- the raster-weather adapter reproduced that same gridded-weather ingest smoke digest through explicit path/subdataset/band selectors and the checked-in NetCDF fixture
- the GRIB metadata adapter reproduced a deterministic ingest smoke digest of `bc31a3138ee807f7` from the checked-in GFS subset and the rerun through the emitted raster-weather manifest matched that same digest
- the GFS/NOMADS provider adapter reused the explicit-cycle, fixture-backed latest-cycle, and live latest-cycle paths to produce that same `bc31a3138ee807f7` digest through the GRIB and raster-weather seams
- the HRRR/NOMADS provider adapter reused the explicit-cycle, fixture-backed latest-cycle, and live latest-cycle paths to produce that same `bc31a3138ee807f7` digest through the GRIB and raster-weather seams
- the LANDFIRE preparation path reproduced that same ingest smoke digest after identity mapping, reprojection/alignment, and package emission
- the local LANDFIRE bundle preparation path reproduced that same ingest smoke digest after zip extraction, filename autodiscovery, and reuse of the existing LANDFIRE plus GeoTIFF preparation seams
- the LFPS preparation path reproduced that same ingest smoke digest after archive replay, multiband GeoTIFF split, slope-component regeneration, and reuse of the existing LANDFIRE plus GeoTIFF preparation seams
- the current core-runtime performance baseline remains the validated Phase 6 CFL-sampling numbers above
- the next remaining data-pipeline weather gap is broader provider coverage beyond the current raster-weather, GRIB, GFS/NOMADS, and HRRR/NOMADS seams

## File map
- `CMakeLists.txt`
- `README.md`
- `docs/reference/MODEL_NOTES.md`
- `include/wf/types.hpp`
- `include/wf/grid.hpp`
- `include/wf/geometry.hpp`
- `include/wf/snapshot.hpp`
- `include/wf/weather.hpp`
- `include/wf/commands.hpp`
- `include/wf/streaming.hpp`
- `include/wf/fuel.hpp`
- `include/wf/ingest.hpp`
- `include/wf/scenario_prep.hpp`
- `include/wf/net.hpp`
- `include/wf/protocol.hpp`
- `include/wf/bridge.hpp`
- `include/wf/engine.hpp`
- `src/geometry.cpp`
- `src/weather.cpp`
- `src/fuel.cpp`
- `src/ingest.cpp`
- `src/scenario_prep.cpp`
- `src/net.cpp`
- `src/protocol.cpp`
- `src/bridge.cpp`
- `src/engine.cpp`
- `examples/demo_main.cpp`
- `tools/wf_ingest_smoke_main.cpp`
- `tools/wf_prepare_landscape_main.cpp`
- `tools/prepare_landscape_geotiff.py`
- `tools/prepare_weather_geotiff.py`
- `tools/prepare_weather_raster.py`
- `tools/prepare_weather_grib.py`
- `tools/prepare_weather_gfs_nomads.py`
- `tools/prepare_weather_hrrr_nomads.py`
- `tools/prepare_landscape_landfire.py`
- `tools/prepare_landscape_landfire_bundle.py`
- `tools/prepare_landscape_landfire_lfps.py`
- `tools/wf_bridge_main.cpp`
- `tools/wf_protocol_client_main.cpp`
- `tests/test_ingest.cpp`
- `tests/test_scenario_prep.cpp`
- `tests/test_protocol.cpp`
- `data/fixtures/ingest_sample/`
- `data/fixtures/geotiff_sample/`
- `data/fixtures/weather_geotiff_sample/`
- `data/fixtures/weather_raster_sample/`
- `data/fixtures/weather_grib_sample/`
- `data/fixtures/weather_gfs_nomads_sample/`
- `data/fixtures/weather_hrrr_nomads_sample/`
- `data/fixtures/landfire_sample/`
- `data/fixtures/landfire_bundle_sample/`
- `data/fixtures/landfire_lfps_sample/`
- `data/fuel/scott_burgan_40_verified.csv`
- `docs/reference/landscape_weather_ingest.md`
- `docs/reference/fuel_catalog_provenance.md`
- `docs/reference/messaging_protocol.md`
- `docs/reference/unreal_client.md`
- `../.archive/2026-03-15_phase4_minimal_unreal_client_plan.md`
- `../.archive/2026-03-15_phase5_terrain_wind_corrections_plan.md`
- `scripts/prepare_landscape.ps1`
- `scripts/prepare_landscape_geotiff.ps1`
- `scripts/prepare_weather_geotiff.ps1`
- `scripts/prepare_weather_raster.ps1`
- `scripts/prepare_weather_grib.ps1`
- `scripts/prepare_weather_gfs_nomads.ps1`
- `scripts/prepare_weather_hrrr_nomads.ps1`
- `scripts/prepare_landscape_landfire.ps1`
- `scripts/prepare_landscape_landfire_bundle.ps1`
- `scripts/prepare_landscape_landfire_lfps.ps1`
- `scripts/build_unreal_client.ps1`
- `scripts/smoke_unreal_client.ps1`
- `ue_client/`
## Full source listings


### `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.20)
project(wildfire_sim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(WF_ENABLE_OPENMP "Enable OpenMP if available" OFF)

if (WF_ENABLE_OPENMP)
  find_package(OpenMP)
endif()

add_library(wildfire_sim
  src/engine.cpp
  src/fuel.cpp
  src/weather.cpp
  src/geometry.cpp
)

target_include_directories(wildfire_sim PUBLIC include)

if (OpenMP_CXX_FOUND)
  target_link_libraries(wildfire_sim PUBLIC OpenMP::OpenMP_CXX)
  target_compile_definitions(wildfire_sim PUBLIC WF_HAS_OPENMP=1)
endif()

if (MSVC)
  target_compile_options(wildfire_sim PRIVATE /W4 /permissive-)
else()
  target_compile_options(wildfire_sim PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(wildfire_demo examples/demo_main.cpp)
target_link_libraries(wildfire_demo PRIVATE wildfire_sim)

```


### `README.md`

```md
# Wildfire simulation engine: realtime-accuracy branch

This branch keeps the efficiency-first architecture and upgrades the model where it buys the most realism per millisecond.

## What changed in this upgrade

Compared with the previous scientific hybrid, this version adds:

- **approximate FBFM40-compatible catalog coverage**: all Scott/Burgan family code groups are represented with approximate parameters, so diverse landscapes can use interoperable fuel IDs without collapsing everything into a tiny starter catalog.
- **better dead/live moisture dynamics**: dead fuels relax toward wetting or drying equilibrium moisture contents with 1h/10h/100h time lags; rain acts as a saturating wetting term.
- **dynamic herbaceous curing**: live herbaceous fuel partially transfers into the dead fine-fuel pool as the live herb moisture dries.
- **point-source acceleration**: newly ignited areas ramp toward equilibrium spread instead of jumping to fully developed spread immediately.
- **event-based spotting**: edge cells can launch spot ignitions stochastically using intensity, wind, crown activity, landing wetness, and suppression overlays. This preserves scalability much better than coupling spotting directly into the PDE update.
- **canopy-aware wind adjustment**: open vs sheltered wind adjustment is blended by canopy cover before surface spread is computed.

## What stays intentionally fast

The core engine is still:

- tiled raster landscape
- narrow active band around the front
- signed-distance `phi` representation
- explicit front advance in active tiles only
- decoupled command/event stream for live interventions and a future Unreal bridge

## Build

```bash
cmake -S . -B build
cmake --build build -j
./build/wildfire_demo
```

## Project layout

- `include/wf/*.hpp` - public API and data structures
- `src/engine.cpp` - spread kernel, active-tile solve, spotting, overlays
- `src/fuel.cpp` - approximate FBFM40-compatible fuel catalog
- `src/weather.cpp` - time-varying weather and moisture update logic
- `examples/demo_main.cpp` - build/run sanity check with live interventions
- `docs/reference/MODEL_NOTES.md` - assumptions, compromises, and next upgrades
- `docs/reference/CODEX_HANDOVER.md` - one-file handoff for future Codex work

## Unreal-facing interface

The engine is still transport-agnostic:

- `submit(CommandPayload)` is the inbound command path
- `attachRealtimeSink(...)` is the outbound push path
- `buildFrameDelta(...)` supports consumptive pull-style synchronization for edge-triggered frame metadata
- `peekFrameDelta(...)` preserves a non-consuming snapshot path for validation and benchmarking

```


### `docs/reference/MODEL_NOTES.md`

```md
# Model notes

This implementation is meant to be **more accurate without giving up real-time interaction on consumer hardware**.

## Included model features

### Surface spread
- Rothermel-style no-wind/no-slope spread
- vectoring of wind and slope contributions
- ellipse-based projection from head fire to arbitrary front normals
- blended open/sheltered wind adjustment via canopy cover

### Moisture
- 1h / 10h / 100h dead fuel moisture fields
- live herbaceous and live woody moisture fields
- wetting/drying equilibrium relaxation
- rain as a saturating wetting pulse
- dynamic herbaceous curing into the dead pool

### Crown linkage
- Van Wagner-style crown initiation threshold
- Cruz-style active/passive crown spread transition
- canopy cover, canopy base height, canopy bulk density, and foliar moisture inputs

### Interventions
- dozer lines as intensity-dependent barriers
- retardant as a longer-lived chemical suppression overlay
- water/hose treatment as a short-lived wetting overlay
- spotting ignitions are still allowed to cross line/barrier treatments when the landing cell can ignite

### Spotting
- stochastic, event-based spotting
- driven by edge intensity, wind speed, crown participation, and a fuel-specific spotting potential
- landing ignition probability reduced by high dead fuel moisture, water, retardant, and barriers

## Still simplified

The engine is still not a CFD or coupled atmosphere model. Important simplifications remain:

- the fuel catalog is **approximate FBFM40-compatible**, not a verbatim Scott/Burgan numeric transcription
- spotting distances and rates are calibrated heuristics, not a full Albini ember transport model
- moisture fields are spatially resolved but still use light-weight timelag relaxation instead of a full Nelson-class moisture model
- heat transfer, convection, and plume feedback are represented only indirectly through semi-empirical spread terms
- no ember size spectrum or explicit firebrand lofting physics
- no fuel consumption submodel beyond burn fraction / duration and intensity decay

## Best next upgrades that still fit the realtime budget

1. replace the approximate fuel catalog with verified Scott/Burgan parameter tables
2. calibrate spotting distance/rate distributions against observed case studies
3. make moisture updating active-tile aware for very large domains
4. add terrain channelling and lee-wind sheltering corrections
5. add optional ensemble / Monte Carlo mode
6. add import/export adapters for LANDFIRE-style landscape rasters
7. add an MTT backend for fast large-batch planning while keeping the current backend for live incident interaction

```


### `include/wf/types.hpp`

```cpp
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>

namespace wf {

constexpr float kEpsilon = 1.0e-6f;
constexpr double kInfinityTime = 1.0e30;

inline float clamp01(float v) {
    return std::clamp(v, 0.0f, 1.0f);
}

struct Vec2f {
    float x = 0.0f;
    float y = 0.0f;

    constexpr Vec2f() = default;
    constexpr Vec2f(float x_, float y_) : x(x_), y(y_) {}

    constexpr Vec2f operator+(const Vec2f& rhs) const { return {x + rhs.x, y + rhs.y}; }
    constexpr Vec2f operator-(const Vec2f& rhs) const { return {x - rhs.x, y - rhs.y}; }
    constexpr Vec2f operator*(float s) const { return {x * s, y * s}; }
    constexpr Vec2f operator/(float s) const { return {x / s, y / s}; }

    Vec2f& operator+=(const Vec2f& rhs) { x += rhs.x; y += rhs.y; return *this; }
    Vec2f& operator-=(const Vec2f& rhs) { x -= rhs.x; y -= rhs.y; return *this; }
    Vec2f& operator*=(float s) { x *= s; y *= s; return *this; }

    [[nodiscard]] float dot(const Vec2f& rhs) const { return x * rhs.x + y * rhs.y; }
    [[nodiscard]] float lengthSquared() const { return x * x + y * y; }
    [[nodiscard]] float length() const { return std::sqrt(lengthSquared()); }
};

inline constexpr Vec2f operator*(float s, const Vec2f& v) { return {v.x * s, v.y * s}; }

struct Vec2i {
    int x = 0;
    int y = 0;
};

struct Bounds2f {
    Vec2f min{};
    Vec2f max{};
    bool valid = false;

    void reset() {
        min = {};
        max = {};
        valid = false;
    }

    void expand(Vec2f p) {
        if (!valid) {
            min = p;
            max = p;
            valid = true;
            return;
        }
        min.x = std::min(min.x, p.x);
        min.y = std::min(min.y, p.y);
        max.x = std::max(max.x, p.x);
        max.y = std::max(max.y, p.y);
    }

    [[nodiscard]] float width() const { return valid ? (max.x - min.x) : 0.0f; }
    [[nodiscard]] float height() const { return valid ? (max.y - min.y) : 0.0f; }
};

struct TileCoord {
    int x = 0;
    int y = 0;

    auto operator<=>(const TileCoord&) const = default;
};

inline float dot(const Vec2f& a, const Vec2f& b) { return a.dot(b); }

inline float cross(const Vec2f& a, const Vec2f& b) {
    return a.x * b.y - a.y * b.x;
}

inline float length(const Vec2f& v) {
    return v.length();
}

inline Vec2f normalize(const Vec2f& v, Vec2f fallback = {1.0f, 0.0f}) {
    const float len = v.length();
    if (len <= kEpsilon) {
        return fallback;
    }
    return v / len;
}

inline float distance(Vec2f a, Vec2f b) {
    return (a - b).length();
}

struct WorldGridSpec {
    std::size_t width = 0;
    std::size_t height = 0;
    float cell_size_m = 1.0f;
    Vec2f origin_m{};
};

} // namespace wf

```


### `include/wf/grid.hpp`

```cpp
#pragma once

#include "wf/types.hpp"

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace wf {

template <typename T>
class Grid2D {
public:
    Grid2D() = default;

    Grid2D(std::size_t width, std::size_t height, float cell_size_m, const T& value = T{}, Vec2f origin_m = {})
        : spec_{width, height, cell_size_m, origin_m}, data_(width * height, value) {}

    [[nodiscard]] bool empty() const { return data_.empty(); }
    [[nodiscard]] std::size_t width() const { return spec_.width; }
    [[nodiscard]] std::size_t height() const { return spec_.height; }
    [[nodiscard]] float cellSizeM() const { return spec_.cell_size_m; }
    [[nodiscard]] Vec2f originM() const { return spec_.origin_m; }
    [[nodiscard]] WorldGridSpec spec() const { return spec_; }
    [[nodiscard]] std::size_t size() const { return data_.size(); }

    [[nodiscard]] bool inBounds(int x, int y) const {
        return x >= 0 && y >= 0 &&
            static_cast<std::size_t>(x) < spec_.width &&
            static_cast<std::size_t>(y) < spec_.height;
    }

    [[nodiscard]] std::size_t index(std::size_t x, std::size_t y) const {
        return y * spec_.width + x;
    }

    [[nodiscard]] std::size_t indexClamped(int x, int y) const {
        const int cx = std::clamp(x, 0, static_cast<int>(spec_.width) - 1);
        const int cy = std::clamp(y, 0, static_cast<int>(spec_.height) - 1);
        return index(static_cast<std::size_t>(cx), static_cast<std::size_t>(cy));
    }

    [[nodiscard]] std::optional<Vec2i> worldToCell(Vec2f p) const {
        const int x = static_cast<int>(std::floor((p.x - spec_.origin_m.x) / spec_.cell_size_m));
        const int y = static_cast<int>(std::floor((p.y - spec_.origin_m.y) / spec_.cell_size_m));
        if (!inBounds(x, y)) {
            return std::nullopt;
        }
        return Vec2i{x, y};
    }

    [[nodiscard]] Vec2f cellCenter(std::size_t x, std::size_t y) const {
        return {
            spec_.origin_m.x + (static_cast<float>(x) + 0.5f) * spec_.cell_size_m,
            spec_.origin_m.y + (static_cast<float>(y) + 0.5f) * spec_.cell_size_m
        };
    }

    T& operator[](std::size_t idx) { return data_[idx]; }
    const T& operator[](std::size_t idx) const { return data_[idx]; }

    T& at(std::size_t x, std::size_t y) { return data_[index(x, y)]; }
    const T& at(std::size_t x, std::size_t y) const { return data_[index(x, y)]; }

    void fill(const T& value) {
        std::fill(data_.begin(), data_.end(), value);
    }

    auto begin() { return data_.begin(); }
    auto end() { return data_.end(); }
    auto begin() const { return data_.begin(); }
    auto end() const { return data_.end(); }

private:
    WorldGridSpec spec_{};
    std::vector<T> data_{};
};

template <typename T>
inline void requireSameGeometry(const Grid2D<T>& grid, const WorldGridSpec& spec, const std::string& name) {
    const auto gs = grid.spec();
    if (gs.width != spec.width || gs.height != spec.height ||
        std::abs(gs.cell_size_m - spec.cell_size_m) > 1.0e-6f ||
        std::abs(gs.origin_m.x - spec.origin_m.x) > 1.0e-6f ||
        std::abs(gs.origin_m.y - spec.origin_m.y) > 1.0e-6f) {
        throw std::runtime_error(name + " grid geometry does not match");
    }
}

} // namespace wf

```


### `include/wf/geometry.hpp`

```cpp
#pragma once

#include "wf/types.hpp"

#include <vector>

namespace wf {

struct Polygon {
    std::vector<Vec2f> vertices;
};

struct Polyline {
    std::vector<Vec2f> points;
    float width_m = 0.0f;
};

[[nodiscard]] float distancePointToSegment(Vec2f p, Vec2f a, Vec2f b);
[[nodiscard]] bool pointInPolygon(Vec2f p, const std::vector<Vec2f>& polygon);
[[nodiscard]] Bounds2f boundsOf(const std::vector<Vec2f>& points);

} // namespace wf

```


### `include/wf/snapshot.hpp`

```cpp
#pragma once

#include "wf/types.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace wf {

struct FrontSample {
    Vec2f world_position_m{};
    float intensity_kwpm = 0.0f;
    float ros_mps = 0.0f;
};

struct TilePayload {
    TileCoord tile{};
    std::size_t width = 0;
    std::size_t height = 0;
    std::vector<float> phi;
    std::vector<float> burn_fraction;
    std::vector<float> intensity_kwpm;
    std::vector<float> retardant_load;
    std::vector<float> water_load;
    std::vector<float> barrier_strength;
};

struct AppliedCommandInfo {
    double time_s = 0.0;
    std::string label;
};

struct FrameDelta {
    double sim_time_s = 0.0;
    Bounds2f active_bounds_m;
    std::vector<FrontSample> front_samples;
    std::vector<TilePayload> tiles;
    std::vector<AppliedCommandInfo> applied_commands;
};

struct SnapshotSummary {
    double sim_time_s = 0.0;
    std::size_t active_tile_count = 0;
    std::size_t burning_cell_count = 0;
    std::size_t burned_cell_count = 0;
    float burned_area_acres = 0.0f;
    float active_fireline_length_m = 0.0f;
    std::size_t queued_command_count = 0;
};

} // namespace wf

```


### `include/wf/weather.hpp`

```cpp
#pragma once

#include "wf/grid.hpp"

#include <vector>

namespace wf {

struct WeatherSample {
    Vec2f wind_mps{};
    float temp_c = 25.0f;
    float rh_pct = 25.0f;
    float precip_mmph = 0.0f;
};

struct WeatherKeyframe {
    double time_s = 0.0;
    Grid2D<float> wind_u_mps;
    Grid2D<float> wind_v_mps;
    Grid2D<float> temp_c;
    Grid2D<float> rh_pct;
    Grid2D<float> precip_mmph;
};

class WeatherTimeline {
public:
    void setFrames(std::vector<WeatherKeyframe> frames);
    [[nodiscard]] WeatherSample sample(std::size_t idx, double time_s) const;
    [[nodiscard]] WeatherSample sample(std::size_t x, std::size_t y, double time_s) const;
    [[nodiscard]] bool empty() const { return frames_.empty(); }

private:
    std::vector<WeatherKeyframe> frames_{};
};

struct FuelMoistureFields {
    Grid2D<float> dead_1h;
    Grid2D<float> dead_10h;
    Grid2D<float> dead_100h;
    Grid2D<float> live_herb;
    Grid2D<float> live_woody;
};

void initializeMoistureFields(FuelMoistureFields& fields, const WorldGridSpec& spec);
void updateMoistureFields(FuelMoistureFields& fields, const WeatherTimeline& weather, double time_s, double dt_s);

} // namespace wf

```


### `include/wf/commands.hpp`

```cpp
#pragma once

#include "wf/geometry.hpp"
#include "wf/types.hpp"

#include <cstdint>
#include <string>
#include <variant>

namespace wf {

struct Ignition {
    Vec2f world_position_m{};
    float radius_m = 10.0f;
    double time_s = 0.0;
};

struct Perimeter {
    Polygon polygon;
};

struct IgnitePointCommand {
    double apply_time_s = 0.0;
    Vec2f center_m{};
    float radius_m = 20.0f;
    std::string label;
};

struct IgniteLineCommand {
    double apply_time_s = 0.0;
    Polyline line;
    std::string label;
};

struct DozerLineCommand {
    double apply_time_s = 0.0;
    Polyline line;
    float barrier_strength = 0.95f;
    float effectiveness_decay_s = 8.0f * 3600.0f;
    std::string label;
};

struct RetardantDropCommand {
    double apply_time_s = 0.0;
    Polyline track;
    float coverage_level = 0.8f;
    float decay_half_life_s = 12.0f * 3600.0f;
    std::string label;
};

struct HoseLineCommand {
    double apply_time_s = 0.0;
    Polyline line;
    float water_load = 1.0f;
    float decay_half_life_s = 20.0f * 60.0f;
    std::string label;
};

using CommandPayload = std::variant<
    IgnitePointCommand,
    IgniteLineCommand,
    DozerLineCommand,
    RetardantDropCommand,
    HoseLineCommand>;

struct Command {
    std::uint64_t sequence = 0;
    CommandPayload payload;
};

inline double commandTime(const CommandPayload& payload) {
    return std::visit([](const auto& cmd) { return cmd.apply_time_s; }, payload);
}

inline std::string commandLabel(const CommandPayload& payload) {
    return std::visit([](const auto& cmd) { return cmd.label; }, payload);
}

} // namespace wf

```


### `include/wf/streaming.hpp`

```cpp
#pragma once

#include "wf/snapshot.hpp"

namespace wf {

class IRealtimeSink {
public:
    virtual ~IRealtimeSink() = default;
    virtual void onFrame(const FrameDelta& frame) = 0;
};

} // namespace wf

```


### `include/wf/fuel.hpp`

```cpp
#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace wf {

struct FuelModel {
    std::uint16_t id = 0;
    std::string code;
    std::string name;

    float dead_1h_load_kgpm2 = 0.10f;
    float dead_10h_load_kgpm2 = 0.05f;
    float dead_100h_load_kgpm2 = 0.02f;
    float live_herb_load_kgpm2 = 0.0f;
    float live_woody_load_kgpm2 = 0.0f;

    float fuel_bed_depth_m = 0.20f;
    float savr_inv_m = 3500.0f;
    float particle_density_kgpm3 = 512.7f;

    float heat_content_dead_kjpkg = 18600.0f;
    float heat_content_live_kjpkg = 18600.0f;
    float total_mineral_content = 0.0555f;
    float effective_mineral_content = 0.0100f;
    float dead_moisture_of_extinction = 0.30f;
    float live_moisture_of_extinction = 1.20f;

    float wind_adjustment_open = 0.50f;
    float wind_adjustment_sheltered = 0.20f;

    bool dynamic_herbaceous = false;

    float retardant_sensitivity = 0.70f;
    float water_sensitivity = 1.00f;

    float flaming_consumption_fraction = 0.75f;
    float burn_duration_s = 600.0f;
    float foliar_moisture_pct = 100.0f;
    float crown_loading_depth_m = 4.0f;
    float canopy_heat_content_kjpkg = 18000.0f;

    float max_length_to_breadth = 8.0f;
    float line_breach_intensity_kwpm = 4000.0f;
    float line_breach_exponent = 1.4f;

    float acceleration_tau_s = 90.0f;
    float spotting_potential = 0.3f;

    float spread_rate_adjustment = 1.0f;

    [[nodiscard]] float totalDeadLoad() const {
        return dead_1h_load_kgpm2 + dead_10h_load_kgpm2 + dead_100h_load_kgpm2;
    }

    [[nodiscard]] float totalLiveLoad() const {
        return live_herb_load_kgpm2 + live_woody_load_kgpm2;
    }

    [[nodiscard]] float totalLoad() const {
        return totalDeadLoad() + totalLiveLoad();
    }
};

class FuelCatalog {
public:
    void add(FuelModel model);
    [[nodiscard]] bool contains(std::uint16_t id) const;
    [[nodiscard]] const FuelModel& get(std::uint16_t id) const;

    static FuelCatalog makeApproximateFBFM40Catalog();

private:
    std::vector<FuelModel> ordered_{};
    std::unordered_map<std::uint16_t, std::size_t> by_id_{};
};

} // namespace wf

```


### `include/wf/engine.hpp`

```cpp
#pragma once

#include "wf/commands.hpp"
#include "wf/fuel.hpp"
#include "wf/grid.hpp"
#include "wf/snapshot.hpp"
#include "wf/streaming.hpp"
#include "wf/weather.hpp"

#include <deque>
#include <memory>
#include <optional>
#include <vector>

namespace wf {

enum class CellState : std::uint8_t {
    Unburned = 0,
    Burning = 1,
    Burned = 2,
};

struct LandscapeStatic {
    Grid2D<std::uint16_t> fuel_model_id;
    Grid2D<float> elevation_m;
    Grid2D<float> slope_x;
    Grid2D<float> slope_y;
    Grid2D<float> canopy_cover;
    Grid2D<float> canopy_base_height_m;
    Grid2D<float> canopy_bulk_density;
    Grid2D<std::uint8_t> burnable_mask;
};

struct DynamicFields {
    Grid2D<float> phi;
    Grid2D<double> arrival_time_s;
    Grid2D<float> burn_fraction;
    Grid2D<float> fireline_intensity_kwpm;
    Grid2D<float> retardant_load;
    Grid2D<float> water_load;
    Grid2D<float> barrier_strength;
    Grid2D<float> retardant_decay_lambda_ps;
    Grid2D<float> water_decay_lambda_ps;
    Grid2D<float> barrier_decay_lambda_ps;
    Grid2D<std::uint8_t> cell_state;
};

struct EngineConfig {
    float cell_size_m = 20.0f;
    std::size_t tile_cells = 64;
    float active_band_m = 120.0f;
    double min_dt_s = 0.25;
    double max_dt_s = 4.0;
    double target_publish_interval_s = 2.0;
    double moisture_update_interval_s = 300.0;
    double phi_reinit_interval_s = 20.0;
    bool enable_crown_fire = true;
    bool enable_spotting = true;
    bool stream_tile_payloads = true;

    // Event-model controls.
    double spotting_interval_s = 10.0;
    float spotting_min_intensity_kwpm = 1800.0f;
    float spotting_max_distance_m = 1800.0f;
    std::size_t spotting_max_events_per_step = 64;
};

class WildfireEngine {
public:
    explicit WildfireEngine(EngineConfig config = {});

    void loadLandscape(LandscapeStatic landscape);
    void loadFuelCatalog(FuelCatalog catalog);
    void setWeatherTimeline(WeatherTimeline timeline);
    void attachRealtimeSink(std::shared_ptr<IRealtimeSink> sink);

    void initializeEmpty();
    void initializeFromIgnitions(const std::vector<Ignition>& ignitions);
    void initializeFromPerimeter(const Perimeter& perimeter, double sim_time_s);

    void submit(CommandPayload command);
    void submit(Command command);

    void advanceTo(double target_time_s);

    [[nodiscard]] SnapshotSummary summary() const;
    [[nodiscard]] FrameDelta buildFrameDelta(bool include_tile_payloads);
    [[nodiscard]] FrameDelta peekFrameDelta(bool include_tile_payloads) const;

    [[nodiscard]] const DynamicFields& dynamicFields() const { return dynamic_; }
    [[nodiscard]] const LandscapeStatic& landscape() const { return landscape_; }
    [[nodiscard]] double simTimeS() const { return sim_time_s_; }

private:
    struct SpreadResult {
        float surface_ros_mps = 0.0f;
        float final_ros_mps = 0.0f;
        float surface_intensity_kwpm = 0.0f;
        float final_intensity_kwpm = 0.0f;
        float crown_fraction_burned = 0.0f;
        Vec2f heading{1.0f, 0.0f};
    };

    [[nodiscard]] FrameDelta composeFrameDelta(
        bool include_tile_payloads,
        const std::vector<AppliedCommandInfo>& applied_commands) const;
    [[nodiscard]] WorldGridSpec spec() const;
    void requireLandscapeLoaded() const;
    void ensureDynamicAllocated();

    void applyDueCommands(double up_to_time_s);
    void applyCommand(const CommandPayload& payload);

    void paintIgnitionCircle(Vec2f center_m, float radius_m, double arrival_time_s);
    void paintIgnitionLine(const Polyline& line, double arrival_time_s);
    void paintDozerLine(const DozerLineCommand& cmd);
    void paintRetardant(const RetardantDropCommand& cmd);
    void paintWater(const HoseLineCommand& cmd);

    void decayOverlays(double dt_s);
    void updateMoistureIfDue(double dt_s);

    [[nodiscard]] double computeStableDt() const;
    void rebuildActiveTiles();
    void advanceFront(double dt_s);
    void reinitializePhi();
    void generateSpottingEvents(double dt_s);

    [[nodiscard]] Vec2f phiGradient(std::size_t x, std::size_t y) const;
    [[nodiscard]] double localArrivalEstimate(std::size_t x, std::size_t y) const;
    [[nodiscard]] SpreadResult computeSpread(std::size_t x, std::size_t y, const Vec2f& normal) const;

    [[nodiscard]] std::vector<FrontSample> extractFrontSamples() const;
    [[nodiscard]] Bounds2f activeBounds() const;

    EngineConfig config_{};
    FuelCatalog fuel_catalog_{};
    WeatherTimeline weather_timeline_{};
    LandscapeStatic landscape_{};
    DynamicFields dynamic_{};
    FuelMoistureFields moisture_{};

    std::vector<TileCoord> active_tiles_{};
    std::deque<Command> command_queue_{};
    std::vector<AppliedCommandInfo> recently_applied_commands_{};
    std::shared_ptr<IRealtimeSink> realtime_sink_{};

    double sim_time_s_ = 0.0;
    double next_publish_time_s_ = 0.0;
    double next_moisture_update_time_s_ = 0.0;
    double next_phi_reinit_time_s_ = 0.0;
    double next_spotting_time_s_ = 0.0;
    std::uint64_t next_command_sequence_ = 1;
};

} // namespace wf

```


### `src/geometry.cpp`

```cpp
#include "wf/geometry.hpp"

#include <algorithm>
#include <cmath>

namespace wf {

float distancePointToSegment(Vec2f p, Vec2f a, Vec2f b) {
    const Vec2f ab = b - a;
    const float denom = std::max(kEpsilon, ab.lengthSquared());
    const float t = std::clamp(dot(p - a, ab) / denom, 0.0f, 1.0f);
    const Vec2f q = a + ab * t;
    return distance(p, q);
}

bool pointInPolygon(Vec2f p, const std::vector<Vec2f>& polygon) {
    if (polygon.size() < 3) {
        return false;
    }
    bool inside = false;
    for (std::size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++) {
        const Vec2f a = polygon[i];
        const Vec2f b = polygon[j];
        const bool intersects = ((a.y > p.y) != (b.y > p.y)) &&
            (p.x < (b.x - a.x) * (p.y - a.y) / std::max(kEpsilon, b.y - a.y) + a.x);
        if (intersects) {
            inside = !inside;
        }
    }
    return inside;
}

Bounds2f boundsOf(const std::vector<Vec2f>& points) {
    Bounds2f b;
    for (const auto& p : points) {
        b.expand(p);
    }
    return b;
}

} // namespace wf

```


### `src/weather.cpp`

```cpp
#include "wf/weather.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace wf {

namespace {

float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

WeatherSample interpolateSample(
    const WeatherKeyframe& a,
    const WeatherKeyframe& b,
    std::size_t idx,
    float t) {
    WeatherSample s;
    s.wind_mps.x = lerp(a.wind_u_mps[idx], b.wind_u_mps[idx], t);
    s.wind_mps.y = lerp(a.wind_v_mps[idx], b.wind_v_mps[idx], t);
    s.temp_c = lerp(a.temp_c[idx], b.temp_c[idx], t);
    s.rh_pct = lerp(a.rh_pct[idx], b.rh_pct[idx], t);
    s.precip_mmph = lerp(a.precip_mmph[idx], b.precip_mmph[idx], t);
    return s;
}

float equilibriumMoisturePercentWetting(float temp_c, float rh_pct) {
    const float rh = std::clamp(rh_pct, 0.0f, 100.0f);
        return 0.618f * std::pow(std::max(1.0f, rh), 0.753f)
        + 10.0f * std::exp((rh - 100.0f) / 10.0f)
        + 0.18f * (21.1f - temp_c) * (1.0f - std::exp(-0.115f * rh));
}

float equilibriumMoisturePercentDrying(float temp_c, float rh_pct) {
    const float rh = std::clamp(rh_pct, 0.0f, 100.0f);
        return 0.942f * std::pow(std::max(1.0f, rh), 0.679f)
        + 11.0f * std::exp((rh - 100.0f) / 10.0f)
        + 0.18f * (21.1f - temp_c) * (1.0f - std::exp(-0.115f * rh));
}

float relaxTimeLag(float current, float equilibrium, float tau_h, float dt_h) {
    const float k = 1.0f - std::exp(-dt_h / std::max(0.01f, tau_h));
    return current + (equilibrium - current) * k;
}

float applyRainWettings(float current, float rain_mm, float strength, float saturation) {
    if (rain_mm <= 0.0f) {
        return current;
    }
    const float headroom = std::max(0.0f, saturation - current);
    const float gain = headroom * (1.0f - std::exp(-rain_mm * strength));
    return current + gain;
}

} // namespace

void WeatherTimeline::setFrames(std::vector<WeatherKeyframe> frames) {
    if (frames.empty()) {
        frames_.clear();
        return;
    }

    const auto spec = frames.front().wind_u_mps.spec();
    for (const auto& frame : frames) {
        requireSameGeometry(frame.wind_u_mps, spec, "weather.wind_u");
        requireSameGeometry(frame.wind_v_mps, spec, "weather.wind_v");
        requireSameGeometry(frame.temp_c, spec, "weather.temp");
        requireSameGeometry(frame.rh_pct, spec, "weather.rh");
        requireSameGeometry(frame.precip_mmph, spec, "weather.precip");
    }

    std::sort(frames.begin(), frames.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.time_s < rhs.time_s;
    });
    frames_ = std::move(frames);
}

WeatherSample WeatherTimeline::sample(std::size_t idx, double time_s) const {
    if (frames_.empty()) {
        return {};
    }
    if (frames_.size() == 1 || time_s <= frames_.front().time_s) {
        return WeatherSample{
            Vec2f{frames_.front().wind_u_mps[idx], frames_.front().wind_v_mps[idx]},
            frames_.front().temp_c[idx],
            frames_.front().rh_pct[idx],
            frames_.front().precip_mmph[idx]
        };
    }
    if (time_s >= frames_.back().time_s) {
        return WeatherSample{
            Vec2f{frames_.back().wind_u_mps[idx], frames_.back().wind_v_mps[idx]},
            frames_.back().temp_c[idx],
            frames_.back().rh_pct[idx],
            frames_.back().precip_mmph[idx]
        };
    }

    auto upper = std::lower_bound(frames_.begin(), frames_.end(), time_s, [](const auto& frame, double t) {
        return frame.time_s < t;
    });
    const auto lower = upper - 1;
    const double span = upper->time_s - lower->time_s;
    const float t = static_cast<float>((time_s - lower->time_s) / std::max(1.0e-6, span));
    return interpolateSample(*lower, *upper, idx, t);
}

WeatherSample WeatherTimeline::sample(std::size_t x, std::size_t y, double time_s) const {
    if (frames_.empty()) {
        return {};
    }
    return sample(frames_.front().wind_u_mps.index(x, y), time_s);
}

void initializeMoistureFields(FuelMoistureFields& fields, const WorldGridSpec& spec) {
    fields.dead_1h = Grid2D<float>(spec.width, spec.height, spec.cell_size_m, 0.05f, spec.origin_m);
    fields.dead_10h = Grid2D<float>(spec.width, spec.height, spec.cell_size_m, 0.07f, spec.origin_m);
    fields.dead_100h = Grid2D<float>(spec.width, spec.height, spec.cell_size_m, 0.09f, spec.origin_m);
    fields.live_herb = Grid2D<float>(spec.width, spec.height, spec.cell_size_m, 0.60f, spec.origin_m);
    fields.live_woody = Grid2D<float>(spec.width, spec.height, spec.cell_size_m, 0.90f, spec.origin_m);
}

void updateMoistureFields(
    FuelMoistureFields& fields,
    const WeatherTimeline& weather,
    double time_s,
    double dt_s) {
    if (fields.dead_1h.empty()) {
        return;
    }

    const float dt_h = static_cast<float>(dt_s / 3600.0);
#ifdef WF_HAS_OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (long long idx = 0; idx < static_cast<long long>(fields.dead_1h.size()); ++idx) {
        const auto sample = weather.sample(idx, time_s);
        const float wet_emc = 0.01f * std::clamp(equilibriumMoisturePercentWetting(sample.temp_c, sample.rh_pct), 1.0f, 60.0f);
        const float dry_emc = 0.01f * std::clamp(equilibriumMoisturePercentDrying(sample.temp_c, sample.rh_pct), 1.0f, 60.0f);
        const float rain_mm = std::max(0.0f, sample.precip_mmph) * dt_h;

        auto relax_component = [&](float current, float tau_h, float rain_strength, float saturation) {
            const float target = current < wet_emc ? wet_emc : dry_emc;
            float next = relaxTimeLag(current, target, tau_h, dt_h);
            next = applyRainWettings(next, rain_mm, rain_strength, saturation);
            return next;
        };

        fields.dead_1h[idx] = std::clamp(relax_component(fields.dead_1h[idx], 1.0f, 1.15f, 2.50f), 0.01f, 2.50f);
        fields.dead_10h[idx] = std::clamp(relax_component(fields.dead_10h[idx], 10.0f, 0.40f, 2.00f), 0.02f, 2.00f);
        fields.dead_100h[idx] = std::clamp(relax_component(fields.dead_100h[idx], 100.0f, 0.12f, 1.60f), 0.03f, 1.60f);

        const float drought = std::clamp((0.12f - fields.dead_10h[idx]) / 0.10f, 0.0f, 1.0f);
        const float live_herb_target = std::clamp(1.20f - 0.85f * drought + 0.10f * (sample.rh_pct / 100.0f), 0.30f, 1.40f);
        const float live_woody_target = std::clamp(1.30f - 0.45f * drought + 0.08f * (sample.rh_pct / 100.0f), 0.55f, 1.60f);

        fields.live_herb[idx] = std::clamp(relax_component(fields.live_herb[idx], 96.0f, 0.08f, 2.50f), 0.25f, 2.50f);
        fields.live_woody[idx] = std::clamp(relax_component(fields.live_woody[idx], 240.0f, 0.04f, 2.80f), 0.45f, 2.80f);

        fields.live_herb[idx] = relaxTimeLag(fields.live_herb[idx], live_herb_target, 96.0f, dt_h);
        fields.live_woody[idx] = relaxTimeLag(fields.live_woody[idx], live_woody_target, 240.0f, dt_h);
    }
}

} // namespace wf

```


### `src/fuel.cpp`

```cpp
#include "wf/fuel.hpp"

#include <stdexcept>
#include <string>
#include <vector>

namespace wf {

void FuelCatalog::add(FuelModel model) {
    by_id_[model.id] = ordered_.size();
    ordered_.push_back(std::move(model));
}

bool FuelCatalog::contains(std::uint16_t id) const {
    return by_id_.find(id) != by_id_.end();
}

const FuelModel& FuelCatalog::get(std::uint16_t id) const {
    const auto it = by_id_.find(id);
    if (it == by_id_.end()) {
        throw std::out_of_range("unknown fuel model id");
    }
    return ordered_[it->second];
}

FuelCatalog FuelCatalog::makeApproximateFBFM40Catalog() {
    FuelCatalog c;

    c.add(FuelModel{
        .id = 0,
        .code = "NB",
        .name = "Nonburnable",
        .dead_1h_load_kgpm2 = 0.0f,
        .dead_10h_load_kgpm2 = 0.0f,
        .dead_100h_load_kgpm2 = 0.0f,
        .live_herb_load_kgpm2 = 0.0f,
        .live_woody_load_kgpm2 = 0.0f,
        .fuel_bed_depth_m = 0.05f,
        .savr_inv_m = 1500.0f,
        .heat_content_dead_kjpkg = 0.0f,
        .heat_content_live_kjpkg = 0.0f,
        .dead_moisture_of_extinction = 1.5f,
        .live_moisture_of_extinction = 2.0f,
        .wind_adjustment_open = 1.0f,
        .wind_adjustment_sheltered = 1.0f,
        .flaming_consumption_fraction = 0.0f,
        .burn_duration_s = 1.0f,
        .foliar_moisture_pct = 100.0f,
        .crown_loading_depth_m = 0.0f,
        .canopy_heat_content_kjpkg = 18000.0f,
        .max_length_to_breadth = 8.0f,
        .line_breach_intensity_kwpm = 4000.0f,
        .line_breach_exponent = 1.4f,
        .acceleration_tau_s = 90.0f,
        .spotting_potential = 0.0f,
        .spread_rate_adjustment = 0.0f
    });

    auto add_grass = [&](int n, float dead1, float liveh, float depth, float savr, float mex, float adj, float tau, float spotting) {
        c.add(FuelModel{
            .id = static_cast<std::uint16_t>(100 + n),
            .code = "GR" + std::to_string(n),
            .name = "Approximate grass fuel model " + std::to_string(n),
            .dead_1h_load_kgpm2 = dead1,
            .dead_10h_load_kgpm2 = 0.02f + 0.01f * n,
            .dead_100h_load_kgpm2 = 0.01f + 0.004f * n,
            .live_herb_load_kgpm2 = liveh,
            .live_woody_load_kgpm2 = 0.01f * static_cast<float>(n > 4),
            .fuel_bed_depth_m = depth,
            .savr_inv_m = savr,
            .dead_moisture_of_extinction = mex,
            .live_moisture_of_extinction = 1.40f,
            .wind_adjustment_open = 0.55f,
            .wind_adjustment_sheltered = 0.28f,
            .dynamic_herbaceous = true,
            .retardant_sensitivity = 0.75f,
            .water_sensitivity = 1.05f,
            .flaming_consumption_fraction = 0.85f,
            .burn_duration_s = 120.0f + 25.0f * n,
            .foliar_moisture_pct = 80.0f,
            .crown_loading_depth_m = 1.0f,
            .max_length_to_breadth = 9.0f,
            .line_breach_intensity_kwpm = 2600.0f + 150.0f * n,
            .acceleration_tau_s = tau,
            .spotting_potential = spotting,
            .spread_rate_adjustment = adj
        });
    };

    add_grass(1, 0.08f, 0.10f, 0.25f, 7200.0f, 0.15f, 1.02f, 35.0f, 0.15f);
    add_grass(2, 0.10f, 0.18f, 0.30f, 7000.0f, 0.15f, 1.02f, 35.0f, 0.18f);
    add_grass(3, 0.16f, 0.26f, 0.45f, 6900.0f, 0.20f, 1.00f, 45.0f, 0.20f);
    add_grass(4, 0.21f, 0.34f, 0.55f, 6800.0f, 0.15f, 1.04f, 45.0f, 0.22f);
    add_grass(5, 0.14f, 0.40f, 0.60f, 6000.0f, 0.40f, 0.92f, 55.0f, 0.18f);
    add_grass(6, 0.20f, 0.48f, 0.90f, 5600.0f, 0.40f, 0.94f, 60.0f, 0.22f);
    add_grass(7, 0.26f, 0.60f, 1.20f, 5200.0f, 0.15f, 0.98f, 60.0f, 0.28f);
    add_grass(8, 0.32f, 0.70f, 1.35f, 5000.0f, 0.15f, 0.99f, 65.0f, 0.30f);
    add_grass(9, 0.38f, 0.82f, 1.55f, 4800.0f, 0.15f, 1.00f, 70.0f, 0.34f);

    auto add_grass_shrub = [&](int n, float dead1, float liveh, float livew, float depth, float mex, float adj) {
        c.add(FuelModel{
            .id = static_cast<std::uint16_t>(120 + n),
            .code = "GS" + std::to_string(n),
            .name = "Approximate grass-shrub fuel model " + std::to_string(n),
            .dead_1h_load_kgpm2 = dead1,
            .dead_10h_load_kgpm2 = 0.05f + 0.02f * n,
            .dead_100h_load_kgpm2 = 0.03f + 0.02f * n,
            .live_herb_load_kgpm2 = liveh,
            .live_woody_load_kgpm2 = livew,
            .fuel_bed_depth_m = depth,
            .savr_inv_m = 4300.0f - 150.0f * n,
            .dead_moisture_of_extinction = mex,
            .live_moisture_of_extinction = 1.60f,
            .wind_adjustment_open = 0.48f,
            .wind_adjustment_sheltered = 0.24f,
            .dynamic_herbaceous = true,
            .retardant_sensitivity = 0.78f,
            .water_sensitivity = 0.92f,
            .flaming_consumption_fraction = 0.80f,
            .burn_duration_s = 300.0f + 80.0f * n,
            .foliar_moisture_pct = 90.0f,
            .crown_loading_depth_m = 1.5f,
            .max_length_to_breadth = 8.5f,
            .line_breach_intensity_kwpm = 3600.0f + 300.0f * n,
            .acceleration_tau_s = 75.0f + 15.0f * n,
            .spotting_potential = 0.28f + 0.06f * n,
            .spread_rate_adjustment = adj
        });
    };

    add_grass_shrub(1, 0.12f, 0.12f, 0.18f, 0.30f, 0.15f, 1.00f);
    add_grass_shrub(2, 0.18f, 0.16f, 0.28f, 0.50f, 0.15f, 0.99f);
    add_grass_shrub(3, 0.25f, 0.22f, 0.40f, 0.80f, 0.40f, 0.94f);
    add_grass_shrub(4, 0.30f, 0.26f, 0.55f, 1.10f, 0.40f, 0.92f);

    auto add_shrub = [&](int n, float dead1, float livew, float depth, float mex, float adj, float spotting) {
        c.add(FuelModel{
            .id = static_cast<std::uint16_t>(140 + n),
            .code = "SH" + std::to_string(n),
            .name = "Approximate shrub fuel model " + std::to_string(n),
            .dead_1h_load_kgpm2 = dead1,
            .dead_10h_load_kgpm2 = 0.08f + 0.03f * n,
            .dead_100h_load_kgpm2 = 0.04f + 0.03f * n,
            .live_herb_load_kgpm2 = 0.02f * static_cast<float>(n <= 3),
            .live_woody_load_kgpm2 = livew,
            .fuel_bed_depth_m = depth,
            .savr_inv_m = 3600.0f - 120.0f * n,
            .dead_moisture_of_extinction = mex,
            .live_moisture_of_extinction = 1.80f,
            .wind_adjustment_open = 0.42f,
            .wind_adjustment_sheltered = 0.22f,
            .dynamic_herbaceous = false,
            .retardant_sensitivity = 0.86f,
            .water_sensitivity = 0.80f,
            .flaming_consumption_fraction = 0.72f,
            .burn_duration_s = 700.0f + 130.0f * n,
            .foliar_moisture_pct = 85.0f + 2.0f * n,
            .crown_loading_depth_m = 2.0f + 0.15f * n,
            .max_length_to_breadth = 7.5f,
            .line_breach_intensity_kwpm = 4800.0f + 350.0f * n,
            .acceleration_tau_s = 120.0f + 12.0f * n,
            .spotting_potential = spotting,
            .spread_rate_adjustment = adj
        });
    };

    add_shrub(1, 0.18f, 0.30f, 0.30f, 0.15f, 1.00f, 0.25f);
    add_shrub(2, 0.22f, 0.50f, 0.50f, 0.15f, 1.00f, 0.30f);
    add_shrub(3, 0.28f, 0.70f, 0.90f, 0.40f, 0.94f, 0.34f);
    add_shrub(4, 0.34f, 0.92f, 1.20f, 0.30f, 0.95f, 0.38f);
    add_shrub(5, 0.42f, 1.05f, 1.50f, 0.15f, 0.98f, 0.42f);
    add_shrub(6, 0.48f, 1.20f, 1.80f, 0.30f, 0.95f, 0.48f);
    add_shrub(7, 0.54f, 1.35f, 2.00f, 0.15f, 0.99f, 0.50f);
    add_shrub(8, 0.60f, 1.48f, 2.30f, 0.40f, 0.94f, 0.54f);
    add_shrub(9, 0.68f, 1.65f, 2.50f, 0.15f, 1.00f, 0.58f);

    auto add_tu = [&](int n, float dead1, float liveh, float livew, float depth, float adj, float spotting) {
        c.add(FuelModel{
            .id = static_cast<std::uint16_t>(160 + n),
            .code = "TU" + std::to_string(n),
            .name = "Approximate timber-understory fuel model " + std::to_string(n),
            .dead_1h_load_kgpm2 = dead1,
            .dead_10h_load_kgpm2 = 0.10f + 0.03f * n,
            .dead_100h_load_kgpm2 = 0.08f + 0.04f * n,
            .live_herb_load_kgpm2 = liveh,
            .live_woody_load_kgpm2 = livew,
            .fuel_bed_depth_m = depth,
            .savr_inv_m = 2900.0f - 80.0f * n,
            .dead_moisture_of_extinction = 0.25f + 0.03f * static_cast<float>(n >= 3),
            .live_moisture_of_extinction = 1.50f,
            .wind_adjustment_open = 0.32f,
            .wind_adjustment_sheltered = 0.18f,
            .dynamic_herbaceous = n <= 2,
            .retardant_sensitivity = 0.74f,
            .water_sensitivity = 0.92f,
            .flaming_consumption_fraction = 0.78f,
            .burn_duration_s = 900.0f + 150.0f * n,
            .foliar_moisture_pct = 95.0f,
            .crown_loading_depth_m = 4.2f,
            .max_length_to_breadth = 6.8f,
            .line_breach_intensity_kwpm = 4700.0f + 350.0f * n,
            .acceleration_tau_s = 115.0f + 15.0f * n,
            .spotting_potential = spotting,
            .spread_rate_adjustment = adj
        });
    };

    add_tu(1, 0.20f, 0.20f, 0.18f, 0.30f, 0.98f, 0.28f);
    add_tu(2, 0.26f, 0.24f, 0.28f, 0.45f, 0.98f, 0.30f);
    add_tu(3, 0.32f, 0.16f, 0.40f, 0.80f, 0.95f, 0.35f);
    add_tu(4, 0.40f, 0.10f, 0.55f, 1.10f, 0.94f, 0.40f);
    add_tu(5, 0.52f, 0.08f, 0.72f, 1.40f, 0.92f, 0.46f);

    auto add_tl = [&](int n, float dead1, float dead10, float dead100, float depth, float mex, float adj, float spotting) {
        c.add(FuelModel{
            .id = static_cast<std::uint16_t>(180 + n),
            .code = "TL" + std::to_string(n),
            .name = "Approximate timber-litter fuel model " + std::to_string(n),
            .dead_1h_load_kgpm2 = dead1,
            .dead_10h_load_kgpm2 = dead10,
            .dead_100h_load_kgpm2 = dead100,
            .live_herb_load_kgpm2 = 0.0f,
            .live_woody_load_kgpm2 = 0.02f * static_cast<float>(n >= 5),
            .fuel_bed_depth_m = depth,
            .savr_inv_m = 2200.0f - 60.0f * n,
            .dead_moisture_of_extinction = mex,
            .live_moisture_of_extinction = 1.40f,
            .wind_adjustment_open = 0.26f,
            .wind_adjustment_sheltered = 0.14f,
            .dynamic_herbaceous = false,
            .retardant_sensitivity = 0.66f,
            .water_sensitivity = 1.02f,
            .flaming_consumption_fraction = 0.86f,
            .burn_duration_s = 1200.0f + 170.0f * n,
            .foliar_moisture_pct = 100.0f,
            .crown_loading_depth_m = 4.5f,
            .max_length_to_breadth = 5.8f,
            .line_breach_intensity_kwpm = 3800.0f + 240.0f * n,
            .acceleration_tau_s = 150.0f + 15.0f * n,
            .spotting_potential = spotting,
            .spread_rate_adjustment = adj
        });
    };

    add_tl(1, 0.10f, 0.04f, 0.02f, 0.05f, 0.25f, 0.88f, 0.10f);
    add_tl(2, 0.14f, 0.05f, 0.03f, 0.06f, 0.25f, 0.90f, 0.11f);
    add_tl(3, 0.18f, 0.07f, 0.04f, 0.08f, 0.20f, 0.93f, 0.12f);
    add_tl(4, 0.24f, 0.08f, 0.05f, 0.10f, 0.25f, 0.92f, 0.14f);
    add_tl(5, 0.34f, 0.12f, 0.08f, 0.12f, 0.25f, 0.95f, 0.18f);
    add_tl(6, 0.44f, 0.15f, 0.10f, 0.16f, 0.25f, 0.95f, 0.22f);
    add_tl(7, 0.56f, 0.20f, 0.12f, 0.20f, 0.25f, 0.96f, 0.24f);
    add_tl(8, 0.68f, 0.26f, 0.15f, 0.24f, 0.35f, 0.93f, 0.28f);
    add_tl(9, 0.80f, 0.32f, 0.18f, 0.28f, 0.35f, 0.93f, 0.30f);

    auto add_sb = [&](int n, float dead1, float dead10, float dead100, float depth, float adj, float spotting) {
        c.add(FuelModel{
            .id = static_cast<std::uint16_t>(200 + n),
            .code = "SB" + std::to_string(n),
            .name = "Approximate slash-blowdown fuel model " + std::to_string(n),
            .dead_1h_load_kgpm2 = dead1,
            .dead_10h_load_kgpm2 = dead10,
            .dead_100h_load_kgpm2 = dead100,
            .live_herb_load_kgpm2 = 0.02f * static_cast<float>(n <= 2),
            .live_woody_load_kgpm2 = 0.06f * static_cast<float>(n <= 2),
            .fuel_bed_depth_m = depth,
            .savr_inv_m = 2600.0f - 120.0f * n,
            .dead_moisture_of_extinction = 0.25f + 0.05f * static_cast<float>(n >= 3),
            .live_moisture_of_extinction = 1.30f,
            .wind_adjustment_open = 0.34f,
            .wind_adjustment_sheltered = 0.18f,
            .dynamic_herbaceous = false,
            .retardant_sensitivity = 0.62f,
            .water_sensitivity = 0.90f,
            .flaming_consumption_fraction = 0.70f,
            .burn_duration_s = 1800.0f + 320.0f * n,
            .foliar_moisture_pct = 100.0f,
            .crown_loading_depth_m = 5.0f,
            .max_length_to_breadth = 6.4f,
            .line_breach_intensity_kwpm = 6200.0f + 800.0f * n,
            .acceleration_tau_s = 180.0f + 20.0f * n,
            .spotting_potential = spotting,
            .spread_rate_adjustment = adj
        });
    };

    add_sb(1, 0.48f, 0.26f, 0.16f, 0.40f, 0.92f, 0.32f);
    add_sb(2, 0.62f, 0.36f, 0.22f, 0.55f, 0.90f, 0.36f);
    add_sb(3, 0.82f, 0.50f, 0.32f, 0.80f, 0.88f, 0.44f);
    add_sb(4, 1.05f, 0.65f, 0.42f, 1.10f, 0.86f, 0.52f);

    return c;
}

} // namespace wf

```


### `src/engine.cpp`

```cpp
#include "wf/engine.hpp"

#include "wf/geometry.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <random>
#include <stdexcept>
#include <utility>

namespace wf {

namespace {

constexpr float kHugePhi = 1.0e6f;
constexpr float kSqrt2 = 1.41421356237f;
constexpr float kLn2 = 0.69314718056f;
constexpr float kKgM2ToLbFt2 = 0.204816144f;
constexpr float kKgM3ToLbFt3 = 0.062428f;
constexpr float kMToFt = 3.2808399f;
constexpr float kFtMinToMps = 0.00508f;
constexpr float kMpsToFtMin = 196.85039f;
constexpr float kKJKgToBtuLb = 0.42992261f;
constexpr float kMpsToKmH = 3.6f;
constexpr float kPi = 3.14159265359f;

struct Node {
    float dist = 0.0f;
    std::size_t idx = 0;

    bool operator>(const Node& other) const {
        return dist > other.dist;
    }
};

void validateLandscape(const LandscapeStatic& landscape) {
    const auto spec = landscape.fuel_model_id.spec();
    requireSameGeometry(landscape.elevation_m, spec, "elevation");
    requireSameGeometry(landscape.slope_x, spec, "slope_x");
    requireSameGeometry(landscape.slope_y, spec, "slope_y");
    requireSameGeometry(landscape.canopy_cover, spec, "canopy_cover");
    requireSameGeometry(landscape.canopy_base_height_m, spec, "canopy_base_height_m");
    requireSameGeometry(landscape.canopy_bulk_density, spec, "canopy_bulk_density");
    requireSameGeometry(landscape.burnable_mask, spec, "burnable_mask");
}

std::size_t tileIndex(std::size_t tx, std::size_t ty, std::size_t tiles_x) {
    return ty * tiles_x + tx;
}

float moistureDamping(float moisture_ratio) {
    const float r = std::clamp(moisture_ratio, 0.0f, 1.0f);
    const float eta = 1.0f - 2.59f * r + 5.11f * r * r - 3.52f * r * r * r;
    return std::clamp(eta, 0.0f, 1.0f);
}

float mineralDamping(float effective_mineral_content) {
    return std::clamp(0.174f * std::pow(std::max(effective_mineral_content, 1.0e-4f), -0.19f), 0.0f, 1.0f);
}

float ellipseLengthToBreadth(float effective_midflame_mph, float max_lw) {
    const float lw = 0.936f * std::exp(0.2566f * effective_midflame_mph)
        + 0.461f * std::exp(-0.1548f * effective_midflame_mph) - 0.397f;
    return std::clamp(lw, 1.0f, std::max(1.0f, max_lw));
}

float crownInitiationIntensityKwM(float canopy_base_height_m, float foliar_moisture_pct) {
    const float cbh = std::max(0.1f, canopy_base_height_m);
    const float foliar = std::max(0.0f, foliar_moisture_pct);
    return std::pow(0.01f * cbh * (460.0f + 26.0f * foliar), 1.5f);
}

float canopyAvailableLoadKgM2(const FuelModel& fuel, float canopy_cover, float canopy_bulk_density) {
    return std::max(0.0f, canopy_cover) * std::max(0.0f, canopy_bulk_density) * std::max(0.0f, fuel.crown_loading_depth_m);
}

float interpolateWindAdjustment(const FuelModel& fuel, float canopy_cover) {
    const float shelter = std::clamp(canopy_cover, 0.0f, 1.0f);
    return fuel.wind_adjustment_open * (1.0f - shelter) + fuel.wind_adjustment_sheltered * shelter;
}

float estimateCuringFraction(bool dynamic_herbaceous, float live_herb_moisture) {
    if (!dynamic_herbaceous) {
        return 0.0f;
    }
    return std::clamp((1.20f - live_herb_moisture) / 0.90f, 0.0f, 0.95f);
}

Vec2f rotateVec(Vec2f v, float radians) {
    const float c = std::cos(radians);
    const float s = std::sin(radians);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}

std::uint64_t splitmix64(std::uint64_t x) {
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}

float hashUnit(std::uint64_t x) {
    const std::uint64_t h = splitmix64(x);
    return static_cast<float>((h >> 40) & 0xFFFFFFull) / static_cast<float>(0x1000000ull);
}

float approxNormal(std::uint64_t a, std::uint64_t b) {
    const float u1 = std::clamp(hashUnit(a), 1.0e-5f, 1.0f - 1.0e-5f);
    const float u2 = hashUnit(b);
    return std::sqrt(-2.0f * std::log(u1)) * std::cos(2.0f * kPi * u2);
}

bool isFiniteArrival(double t) {
    return t < kInfinityTime * 0.5;
}

} // namespace

WildfireEngine::WildfireEngine(EngineConfig config)
    : config_(config),
      fuel_catalog_(FuelCatalog::makeApproximateFBFM40Catalog()) {}

void WildfireEngine::loadLandscape(LandscapeStatic landscape) {
    validateLandscape(landscape);
    landscape_ = std::move(landscape);
    ensureDynamicAllocated();
}

void WildfireEngine::loadFuelCatalog(FuelCatalog catalog) {
    fuel_catalog_ = std::move(catalog);
}

void WildfireEngine::setWeatherTimeline(WeatherTimeline timeline) {
    weather_timeline_ = std::move(timeline);
}

void WildfireEngine::attachRealtimeSink(std::shared_ptr<IRealtimeSink> sink) {
    realtime_sink_ = std::move(sink);
}

WorldGridSpec WildfireEngine::spec() const {
    return landscape_.fuel_model_id.spec();
}

void WildfireEngine::requireLandscapeLoaded() const {
    if (landscape_.fuel_model_id.empty()) {
        throw std::runtime_error("landscape must be loaded before simulation starts");
    }
}

void WildfireEngine::ensureDynamicAllocated() {
    requireLandscapeLoaded();
    const auto s = spec();
    dynamic_.phi = Grid2D<float>(s.width, s.height, s.cell_size_m, kHugePhi, s.origin_m);
    dynamic_.arrival_time_s = Grid2D<double>(s.width, s.height, s.cell_size_m, kInfinityTime, s.origin_m);
    dynamic_.burn_fraction = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.fireline_intensity_kwpm = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.retardant_load = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.water_load = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.barrier_strength = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.retardant_decay_lambda_ps = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.water_decay_lambda_ps = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.barrier_decay_lambda_ps = Grid2D<float>(s.width, s.height, s.cell_size_m, 0.0f, s.origin_m);
    dynamic_.cell_state = Grid2D<std::uint8_t>(s.width, s.height, s.cell_size_m, static_cast<std::uint8_t>(CellState::Unburned), s.origin_m);
    initializeMoistureFields(moisture_, s);
    active_tiles_.clear();
}

void WildfireEngine::initializeEmpty() {
    ensureDynamicAllocated();
    dynamic_.phi.fill(kHugePhi);
    dynamic_.arrival_time_s.fill(kInfinityTime);
    dynamic_.burn_fraction.fill(0.0f);
    dynamic_.fireline_intensity_kwpm.fill(0.0f);
    dynamic_.retardant_load.fill(0.0f);
    dynamic_.water_load.fill(0.0f);
    dynamic_.barrier_strength.fill(0.0f);
    dynamic_.retardant_decay_lambda_ps.fill(0.0f);
    dynamic_.water_decay_lambda_ps.fill(0.0f);
    dynamic_.barrier_decay_lambda_ps.fill(0.0f);
    dynamic_.cell_state.fill(static_cast<std::uint8_t>(CellState::Unburned));
    initializeMoistureFields(moisture_, spec());
    active_tiles_.clear();
    sim_time_s_ = 0.0;
    next_publish_time_s_ = 0.0;
    next_moisture_update_time_s_ = 0.0;
    next_phi_reinit_time_s_ = 0.0;
    next_spotting_time_s_ = 0.0;
    command_queue_.clear();
    next_command_sequence_ = 1;
    recently_applied_commands_.clear();
}

void WildfireEngine::initializeFromIgnitions(const std::vector<Ignition>& ignitions) {
    initializeEmpty();
    for (const auto& ignition : ignitions) {
        paintIgnitionCircle(ignition.world_position_m, ignition.radius_m, ignition.time_s);
    }
    reinitializePhi();
    rebuildActiveTiles();
}

void WildfireEngine::initializeFromPerimeter(const Perimeter& perimeter, double sim_time_s) {
    initializeEmpty();
    if (perimeter.polygon.vertices.size() < 3) {
        return;
    }

    sim_time_s_ = sim_time_s;
    const auto s = spec();
    for (std::size_t y = 0; y < s.height; ++y) {
        for (std::size_t x = 0; x < s.width; ++x) {
            const auto idx = dynamic_.phi.index(x, y);
            if (landscape_.burnable_mask[idx] == 0U) {
                dynamic_.phi[idx] = kHugePhi;
                continue;
            }
            const auto p = dynamic_.phi.cellCenter(x, y);
            if (pointInPolygon(p, perimeter.polygon.vertices)) {
                dynamic_.phi[idx] = -1.0f;
                dynamic_.arrival_time_s[idx] = sim_time_s;
                dynamic_.cell_state[idx] = static_cast<std::uint8_t>(CellState::Burning);
                dynamic_.burn_fraction[idx] = 0.15f;
            } else {
                dynamic_.phi[idx] = 1.0f;
            }
        }
    }
    reinitializePhi();
    rebuildActiveTiles();
}

void WildfireEngine::submit(CommandPayload command) {
    submit(Command{next_command_sequence_++, std::move(command)});
}

void WildfireEngine::submit(Command command) {
    const auto key = commandTime(command.payload);
    auto it = std::upper_bound(command_queue_.begin(), command_queue_.end(), std::pair<double, std::uint64_t>{key, command.sequence},
        [](const auto& lhs, const auto& rhs) {
            const auto rhs_key = commandTime(rhs.payload);
            if (lhs.first == rhs_key) {
                return lhs.second < rhs.sequence;
            }
            return lhs.first < rhs_key;
        });
    command_queue_.insert(it, std::move(command));
}

void WildfireEngine::advanceTo(double target_time_s) {
    requireLandscapeLoaded();
    if (target_time_s < sim_time_s_) {
        throw std::runtime_error("advanceTo target time must be >= current simulation time");
    }

    while (sim_time_s_ + 1.0e-9 < target_time_s) {
        applyDueCommands(sim_time_s_);
        rebuildActiveTiles();

        if (active_tiles_.empty()) {
            if (command_queue_.empty()) {
                sim_time_s_ = target_time_s;
                break;
            }

            const double next_command_time_s = commandTime(command_queue_.front().payload);
            if (next_command_time_s > sim_time_s_ + 1.0e-9) {
                sim_time_s_ = std::min(target_time_s, next_command_time_s);
                if (sim_time_s_ + 1.0e-9 >= target_time_s) {
                    applyDueCommands(sim_time_s_);
                    rebuildActiveTiles();
                    break;
                }
                continue;
            }
        }

        const double dt = std::min({computeStableDt(), config_.max_dt_s, target_time_s - sim_time_s_});
        decayOverlays(dt);
        updateMoistureIfDue(dt);
        advanceFront(dt);
        sim_time_s_ += dt;
        generateSpottingEvents(dt);
        applyDueCommands(sim_time_s_);

        if (sim_time_s_ >= next_phi_reinit_time_s_) {
            reinitializePhi();
            next_phi_reinit_time_s_ = sim_time_s_ + config_.phi_reinit_interval_s;
        }

        rebuildActiveTiles();

        if (realtime_sink_ && sim_time_s_ >= next_publish_time_s_) {
            realtime_sink_->onFrame(buildFrameDelta(config_.stream_tile_payloads));
            next_publish_time_s_ = sim_time_s_ + config_.target_publish_interval_s;
        }
    }
}

void WildfireEngine::applyDueCommands(double up_to_time_s) {
    while (!command_queue_.empty() && commandTime(command_queue_.front().payload) <= up_to_time_s + 1.0e-9) {
        recently_applied_commands_.push_back({commandTime(command_queue_.front().payload), commandLabel(command_queue_.front().payload)});
        applyCommand(command_queue_.front().payload);
        command_queue_.pop_front();
    }
}

void WildfireEngine::applyCommand(const CommandPayload& payload) {
    std::visit([this](const auto& cmd) {
        using T = std::decay_t<decltype(cmd)>;
        if constexpr (std::is_same_v<T, IgnitePointCommand>) {
            paintIgnitionCircle(cmd.center_m, cmd.radius_m, cmd.apply_time_s);
        } else if constexpr (std::is_same_v<T, IgniteLineCommand>) {
            paintIgnitionLine(cmd.line, cmd.apply_time_s);
        } else if constexpr (std::is_same_v<T, DozerLineCommand>) {
            paintDozerLine(cmd);
        } else if constexpr (std::is_same_v<T, RetardantDropCommand>) {
            paintRetardant(cmd);
        } else if constexpr (std::is_same_v<T, HoseLineCommand>) {
            paintWater(cmd);
        }
    }, payload);
}

void WildfireEngine::paintIgnitionCircle(Vec2f center_m, float radius_m, double arrival_time_s) {
    if (radius_m <= 0.0f) {
        return;
    }
    const auto maybe_center = dynamic_.phi.worldToCell(center_m);
    if (!maybe_center) {
        return;
    }
    const int radius_cells = static_cast<int>(std::ceil(radius_m / spec().cell_size_m));
    const int cx = maybe_center->x;
    const int cy = maybe_center->y;
    for (int y = cy - radius_cells; y <= cy + radius_cells; ++y) {
        for (int x = cx - radius_cells; x <= cx + radius_cells; ++x) {
            if (!dynamic_.phi.inBounds(x, y)) {
                continue;
            }
            const auto ux = static_cast<std::size_t>(x);
            const auto uy = static_cast<std::size_t>(y);
            const auto idx = dynamic_.phi.index(ux, uy);
            if (landscape_.burnable_mask[idx] == 0U) {
                continue;
            }
            const auto p = dynamic_.phi.cellCenter(ux, uy);
            const float d = distance(p, center_m);
            if (d <= radius_m) {
                dynamic_.phi[idx] = std::min(dynamic_.phi[idx], -(radius_m - d));
                dynamic_.arrival_time_s[idx] = std::min(dynamic_.arrival_time_s[idx], arrival_time_s);
                dynamic_.cell_state[idx] = static_cast<std::uint8_t>(CellState::Burning);
            }
        }
    }
}

void WildfireEngine::paintIgnitionLine(const Polyline& line, double arrival_time_s) {
    if (line.points.size() < 2 || line.width_m <= 0.0f) {
        return;
    }
    const Bounds2f b = boundsOf(line.points);
    const float half_w = std::max(0.5f * line.width_m, spec().cell_size_m * 0.35f);
    const int min_x = std::max(0, static_cast<int>(std::floor((b.min.x - half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int min_y = std::max(0, static_cast<int>(std::floor((b.min.y - half_w - spec().origin_m.y) / spec().cell_size_m)));
    const int max_x = std::min(static_cast<int>(spec().width) - 1, static_cast<int>(std::ceil((b.max.x + half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int max_y = std::min(static_cast<int>(spec().height) - 1, static_cast<int>(std::ceil((b.max.y + half_w - spec().origin_m.y) / spec().cell_size_m)));

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const auto ux = static_cast<std::size_t>(x);
            const auto uy = static_cast<std::size_t>(y);
            const auto idx = dynamic_.phi.index(ux, uy);
            if (landscape_.burnable_mask[idx] == 0U) {
                continue;
            }
            const auto p = dynamic_.phi.cellCenter(ux, uy);
            float best = std::numeric_limits<float>::max();
            for (std::size_t i = 1; i < line.points.size(); ++i) {
                best = std::min(best, distancePointToSegment(p, line.points[i - 1], line.points[i]));
            }
            if (best <= half_w) {
                dynamic_.phi[idx] = std::min(dynamic_.phi[idx], -(half_w - best));
                dynamic_.arrival_time_s[idx] = std::min(dynamic_.arrival_time_s[idx], arrival_time_s);
                dynamic_.cell_state[idx] = static_cast<std::uint8_t>(CellState::Burning);
            }
        }
    }
}

void WildfireEngine::paintDozerLine(const DozerLineCommand& cmd) {
    if (cmd.line.points.size() < 2 || cmd.line.width_m <= 0.0f) {
        return;
    }
    const Bounds2f b = boundsOf(cmd.line.points);
    const float half_w = 0.5f * cmd.line.width_m;
    const float lambda = cmd.effectiveness_decay_s > 0.0f ? kLn2 / cmd.effectiveness_decay_s : 0.0f;
    const int min_x = std::max(0, static_cast<int>(std::floor((b.min.x - half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int min_y = std::max(0, static_cast<int>(std::floor((b.min.y - half_w - spec().origin_m.y) / spec().cell_size_m)));
    const int max_x = std::min(static_cast<int>(spec().width) - 1, static_cast<int>(std::ceil((b.max.x + half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int max_y = std::min(static_cast<int>(spec().height) - 1, static_cast<int>(std::ceil((b.max.y + half_w - spec().origin_m.y) / spec().cell_size_m)));

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const auto ux = static_cast<std::size_t>(x);
            const auto uy = static_cast<std::size_t>(y);
            const auto idx = dynamic_.phi.index(ux, uy);
            const auto p = dynamic_.phi.cellCenter(ux, uy);
            float best = std::numeric_limits<float>::max();
            for (std::size_t i = 1; i < cmd.line.points.size(); ++i) {
                best = std::min(best, distancePointToSegment(p, cmd.line.points[i - 1], cmd.line.points[i]));
            }
            if (best <= half_w) {
                const float proximity = 1.0f - std::clamp(best / std::max(half_w, 0.1f), 0.0f, 1.0f);
                dynamic_.barrier_strength[idx] = std::max(dynamic_.barrier_strength[idx], cmd.barrier_strength * proximity);
                dynamic_.barrier_decay_lambda_ps[idx] = std::max(dynamic_.barrier_decay_lambda_ps[idx], lambda);
            }
        }
    }
}

void WildfireEngine::paintRetardant(const RetardantDropCommand& cmd) {
    if (cmd.track.points.size() < 2 || cmd.track.width_m <= 0.0f) {
        return;
    }
    const Bounds2f b = boundsOf(cmd.track.points);
    const float half_w = 0.5f * cmd.track.width_m;
    const float lambda = cmd.decay_half_life_s > 0.0f ? kLn2 / cmd.decay_half_life_s : 0.0f;
    const int min_x = std::max(0, static_cast<int>(std::floor((b.min.x - half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int min_y = std::max(0, static_cast<int>(std::floor((b.min.y - half_w - spec().origin_m.y) / spec().cell_size_m)));
    const int max_x = std::min(static_cast<int>(spec().width) - 1, static_cast<int>(std::ceil((b.max.x + half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int max_y = std::min(static_cast<int>(spec().height) - 1, static_cast<int>(std::ceil((b.max.y + half_w - spec().origin_m.y) / spec().cell_size_m)));

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const auto ux = static_cast<std::size_t>(x);
            const auto uy = static_cast<std::size_t>(y);
            const auto idx = dynamic_.phi.index(ux, uy);
            const auto p = dynamic_.phi.cellCenter(ux, uy);
            float best = std::numeric_limits<float>::max();
            for (std::size_t i = 1; i < cmd.track.points.size(); ++i) {
                best = std::min(best, distancePointToSegment(p, cmd.track.points[i - 1], cmd.track.points[i]));
            }
            if (best <= half_w) {
                const float proximity = 1.0f - std::clamp(best / std::max(half_w, 0.1f), 0.0f, 1.0f);
                dynamic_.retardant_load[idx] = std::max(dynamic_.retardant_load[idx], cmd.coverage_level * proximity);
                dynamic_.retardant_decay_lambda_ps[idx] = std::max(dynamic_.retardant_decay_lambda_ps[idx], lambda);
            }
        }
    }
}

void WildfireEngine::paintWater(const HoseLineCommand& cmd) {
    if (cmd.line.points.size() < 2 || cmd.line.width_m <= 0.0f) {
        return;
    }
    const Bounds2f b = boundsOf(cmd.line.points);
    const float half_w = 0.5f * cmd.line.width_m;
    const float lambda = cmd.decay_half_life_s > 0.0f ? kLn2 / cmd.decay_half_life_s : 0.0f;
    const int min_x = std::max(0, static_cast<int>(std::floor((b.min.x - half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int min_y = std::max(0, static_cast<int>(std::floor((b.min.y - half_w - spec().origin_m.y) / spec().cell_size_m)));
    const int max_x = std::min(static_cast<int>(spec().width) - 1, static_cast<int>(std::ceil((b.max.x + half_w - spec().origin_m.x) / spec().cell_size_m)));
    const int max_y = std::min(static_cast<int>(spec().height) - 1, static_cast<int>(std::ceil((b.max.y + half_w - spec().origin_m.y) / spec().cell_size_m)));

    for (int y = min_y; y <= max_y; ++y) {
        for (int x = min_x; x <= max_x; ++x) {
            const auto ux = static_cast<std::size_t>(x);
            const auto uy = static_cast<std::size_t>(y);
            const auto idx = dynamic_.phi.index(ux, uy);
            const auto p = dynamic_.phi.cellCenter(ux, uy);
            float best = std::numeric_limits<float>::max();
            for (std::size_t i = 1; i < cmd.line.points.size(); ++i) {
                best = std::min(best, distancePointToSegment(p, cmd.line.points[i - 1], cmd.line.points[i]));
            }
            if (best <= half_w) {
                const float proximity = 1.0f - std::clamp(best / std::max(half_w, 0.1f), 0.0f, 1.0f);
                dynamic_.water_load[idx] = std::max(dynamic_.water_load[idx], cmd.water_load * proximity);
                dynamic_.water_decay_lambda_ps[idx] = std::max(dynamic_.water_decay_lambda_ps[idx], lambda);
            }
        }
    }
}

void WildfireEngine::decayOverlays(double dt_s) {
    const float dt = static_cast<float>(dt_s);
#ifdef WF_HAS_OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (long long idx = 0; idx < static_cast<long long>(dynamic_.retardant_load.size()); ++idx) {
        dynamic_.retardant_load[idx] *= std::exp(-dynamic_.retardant_decay_lambda_ps[idx] * dt);
        dynamic_.water_load[idx] *= std::exp(-dynamic_.water_decay_lambda_ps[idx] * dt);
        dynamic_.barrier_strength[idx] *= std::exp(-dynamic_.barrier_decay_lambda_ps[idx] * dt);
    }
}

void WildfireEngine::updateMoistureIfDue(double dt_s) {
    if (sim_time_s_ + dt_s + 1.0e-9 >= next_moisture_update_time_s_) {
        const double delta = next_moisture_update_time_s_ <= sim_time_s_ ? dt_s : next_moisture_update_time_s_ - sim_time_s_;
        updateMoistureFields(moisture_, weather_timeline_, sim_time_s_, delta);
        next_moisture_update_time_s_ = sim_time_s_ + config_.moisture_update_interval_s;
    }
}

double WildfireEngine::computeStableDt() const {
    const auto s = spec();
    float max_ros = 0.05f;
#ifdef WF_HAS_OPENMP
#pragma omp parallel for reduction(max:max_ros) schedule(static)
#endif
    for (long long tile_i = 0; tile_i < static_cast<long long>(active_tiles_.size()); ++tile_i) {
        const auto& tile = active_tiles_[static_cast<std::size_t>(tile_i)];
        const std::size_t x0 = static_cast<std::size_t>(tile.x) * config_.tile_cells;
        const std::size_t y0 = static_cast<std::size_t>(tile.y) * config_.tile_cells;
        const std::size_t x1 = std::min(s.width, x0 + config_.tile_cells);
        const std::size_t y1 = std::min(s.height, y0 + config_.tile_cells);
        for (std::size_t y = y0; y < y1; ++y) {
            for (std::size_t x = x0; x < x1; ++x) {
                const auto idx = dynamic_.phi.index(x, y);
                if (std::abs(dynamic_.phi[idx]) > config_.active_band_m &&
                    dynamic_.cell_state[idx] != static_cast<std::uint8_t>(CellState::Burning)) {
                    continue;
                }
                const auto g = phiGradient(x, y);
                const auto n = normalize(g);
                max_ros = std::max(max_ros, computeSpread(x, y, n).final_ros_mps);
            }
        }
    }
    const double cfl = 0.35 * static_cast<double>(s.cell_size_m) / static_cast<double>(max_ros);
    return std::clamp(cfl, config_.min_dt_s, config_.max_dt_s);
}

void WildfireEngine::rebuildActiveTiles() {
    active_tiles_.clear();
    const auto s = spec();
    const std::size_t tiles_x = (s.width + config_.tile_cells - 1) / config_.tile_cells;
    const std::size_t tiles_y = (s.height + config_.tile_cells - 1) / config_.tile_cells;
    std::vector<std::uint8_t> seen(tiles_x * tiles_y, 0U);

    for (std::size_t y = 0; y < s.height; ++y) {
        for (std::size_t x = 0; x < s.width; ++x) {
            const auto idx = dynamic_.phi.index(x, y);
            const bool near_front = std::abs(dynamic_.phi[idx]) <= config_.active_band_m;
            const bool burning = dynamic_.cell_state[idx] == static_cast<std::uint8_t>(CellState::Burning);
            if (!near_front && !burning) {
                continue;
            }
            const std::size_t tx = x / config_.tile_cells;
            const std::size_t ty = y / config_.tile_cells;
            const auto flat = tileIndex(tx, ty, tiles_x);
            if (seen[flat] == 0U) {
                seen[flat] = 1U;
                active_tiles_.push_back(TileCoord{static_cast<int>(tx), static_cast<int>(ty)});
            }
        }
    }
}

Vec2f WildfireEngine::phiGradient(std::size_t x, std::size_t y) const {
    const auto xm = dynamic_.phi.indexClamped(static_cast<int>(x) - 1, static_cast<int>(y));
    const auto xp = dynamic_.phi.indexClamped(static_cast<int>(x) + 1, static_cast<int>(y));
    const auto ym = dynamic_.phi.indexClamped(static_cast<int>(x), static_cast<int>(y) - 1);
    const auto yp = dynamic_.phi.indexClamped(static_cast<int>(x), static_cast<int>(y) + 1);
    const float inv_2h = 0.5f / dynamic_.phi.cellSizeM();
    return {
        (dynamic_.phi[xp] - dynamic_.phi[xm]) * inv_2h,
        (dynamic_.phi[yp] - dynamic_.phi[ym]) * inv_2h
    };
}

double WildfireEngine::localArrivalEstimate(std::size_t x, std::size_t y) const {
    const std::array<Vec2i, 5> offsets{{{0, 0}, {-1, 0}, {1, 0}, {0, -1}, {0, 1}}};
    double best = kInfinityTime;
    for (const auto& o : offsets) {
        const auto idx = dynamic_.arrival_time_s.indexClamped(static_cast<int>(x) + o.x, static_cast<int>(y) + o.y);
        best = std::min(best, dynamic_.arrival_time_s[idx]);
    }
    return best;
}

WildfireEngine::SpreadResult WildfireEngine::computeSpread(std::size_t x, std::size_t y, const Vec2f& normal) const {
    SpreadResult result{};
    const auto idx = dynamic_.phi.index(x, y);
    if (landscape_.burnable_mask[idx] == 0U) {
        return result;
    }

    const auto fuel_id = landscape_.fuel_model_id[idx];
    if (!fuel_catalog_.contains(fuel_id)) {
        return result;
    }
    const auto& fuel = fuel_catalog_.get(fuel_id);
    if (fuel.spread_rate_adjustment <= 0.0f || fuel.totalLoad() <= 0.0f) {
        return result;
    }

    const auto weather = weather_timeline_.empty() ? WeatherSample{} : weather_timeline_.sample(x, y, sim_time_s_);
    const float canopy_cover = std::clamp(landscape_.canopy_cover[idx], 0.0f, 1.0f);
    const float wind_adj = std::clamp(interpolateWindAdjustment(fuel, canopy_cover), 0.05f, 1.0f);
    const Vec2f midflame_wind = weather.wind_mps * wind_adj;
    const float wind_speed_mps = midflame_wind.length();
    const Vec2f wind_dir = normalize(midflame_wind, normal);

    const Vec2f topo_slope{landscape_.slope_x[idx], landscape_.slope_y[idx]};
    const float tan_slope = topo_slope.length();
    const Vec2f slope_dir = normalize(topo_slope, wind_dir);

    const float live_herb_m = moisture_.live_herb[idx];
    const float live_woody_m = moisture_.live_woody[idx];
    const float curing = estimateCuringFraction(fuel.dynamic_herbaceous, live_herb_m);

    const float cured_herb = fuel.live_herb_load_kgpm2 * curing;
    const float live_herb_load = fuel.live_herb_load_kgpm2 - cured_herb;

    const float dead_load = fuel.dead_1h_load_kgpm2 + fuel.dead_10h_load_kgpm2 + fuel.dead_100h_load_kgpm2 + cured_herb;
    const float live_load = live_herb_load + fuel.live_woody_load_kgpm2;
    const float total_load = dead_load + live_load;
    if (total_load <= 1.0e-6f) {
        return result;
    }

    const float dead_m = (
        moisture_.dead_1h[idx] * (fuel.dead_1h_load_kgpm2 + cured_herb) +
        moisture_.dead_10h[idx] * fuel.dead_10h_load_kgpm2 +
        moisture_.dead_100h[idx] * fuel.dead_100h_load_kgpm2
    ) / std::max(dead_load, 1.0e-5f);

    const float live_m = (
        live_herb_m * live_herb_load +
        live_woody_m * fuel.live_woody_load_kgpm2
    ) / std::max(live_load, 1.0e-5f);

    const float water_load = dynamic_.water_load[idx];
    const float retardant_load = dynamic_.retardant_load[idx];
    const float precip = std::max(0.0f, weather.precip_mmph);

    const float effective_dead_m = dead_m + 0.14f * fuel.water_sensitivity * water_load
        + 0.10f * fuel.retardant_sensitivity * retardant_load + 0.008f * precip;
    const float effective_live_m = live_m + 0.08f * fuel.water_sensitivity * water_load
        + 0.05f * fuel.retardant_sensitivity * retardant_load + 0.003f * precip;

    const float dead_eta = moistureDamping(effective_dead_m / std::max(0.01f, fuel.dead_moisture_of_extinction));
    const float live_eta = moistureDamping(effective_live_m / std::max(0.20f, fuel.live_moisture_of_extinction));
    const float eta_s = mineralDamping(fuel.effective_mineral_content);

    const float sigma_ft = std::max(1.0f, fuel.savr_inv_m * 0.3048f);
    const float w0_lb_ft2 = total_load * kKgM2ToLbFt2;
    const float delta_ft = std::max(0.05f, fuel.fuel_bed_depth_m * kMToFt);
    const float rho_p_lb_ft3 = std::max(16.0f, fuel.particle_density_kgpm3 * kKgM3ToLbFt3);

    const float rho_b = w0_lb_ft2 / delta_ft;
    const float beta = std::max(1.0e-4f, rho_b / rho_p_lb_ft3);
    const float beta_op = std::max(1.0e-4f, 3.348f * std::pow(sigma_ft, -0.8189f));
    const float beta_ratio = std::clamp(beta / beta_op, 0.01f, 4.0f);
    const float a = 133.0f * std::pow(sigma_ft, -0.7913f);
    const float sigma15 = std::pow(sigma_ft, 1.5f);
    const float gamma_max = sigma15 / (495.0f + 0.0594f * sigma15);
    const float gamma = gamma_max * std::pow(beta_ratio, a) * std::exp(a * (1.0f - beta_ratio));

    const float w_n_dead = dead_load * kKgM2ToLbFt2 * (1.0f - fuel.total_mineral_content);
    const float w_n_live = live_load * kKgM2ToLbFt2 * (1.0f - fuel.total_mineral_content);
    const float heat_dead_btu_lb = fuel.heat_content_dead_kjpkg * kKJKgToBtuLb;
    const float heat_live_btu_lb = fuel.heat_content_live_kjpkg * kKJKgToBtuLb;

    const float ir_btu_ft2_min = gamma * eta_s *
        (w_n_dead * heat_dead_btu_lb * dead_eta + w_n_live * heat_live_btu_lb * live_eta);

    const float xi = std::exp((0.792f + 0.681f * std::sqrt(sigma_ft)) * (beta + 0.1f))
        / (192.0f + 0.2595f * sigma_ft);
    const float epsilon = std::exp(-138.0f / sigma_ft);
    const float q_ig = 250.0f + 1116.0f * std::clamp(effective_dead_m, 0.0f, 2.0f);

    float r0_ft_min = 0.0f;
    const float denom = rho_b * epsilon * q_ig;
    if (denom > 1.0e-6f) {
        r0_ft_min = (ir_btu_ft2_min * xi) / denom;
    }
    float r0_mps = std::max(0.0f, r0_ft_min * kFtMinToMps * fuel.spread_rate_adjustment);
    if (!std::isfinite(r0_mps) || r0_mps <= 0.0f) {
        return result;
    }

    const float c = 7.47f * std::exp(-0.133f * std::pow(sigma_ft, 0.55f));
    const float b = 0.02526f * std::pow(sigma_ft, 0.54f);
    const float e = 0.715f * std::exp(-3.59e-4f * sigma_ft);

    float wind_ft_min = wind_speed_mps * kMpsToFtMin;
    const float wind_cap_ft_min = 96.3f * std::cbrt(std::max(ir_btu_ft2_min, 0.0f)) * 1.75f;
    if (wind_cap_ft_min > 0.0f) {
        wind_ft_min = std::min(wind_ft_min, wind_cap_ft_min);
    }

    const float phi_w = wind_ft_min > 0.0f ? c * std::pow(wind_ft_min, b) * std::pow(beta_ratio, -e) : 0.0f;
    const float phi_s = 5.275f * std::pow(beta, -0.3f) * tan_slope * tan_slope;
    const Vec2f phi_vec = wind_dir * phi_w + slope_dir * phi_s;
    const float phi_mag = phi_vec.length();
    const Vec2f heading = phi_mag > kEpsilon ? normalize(phi_vec, normal)
        : (wind_speed_mps > kEpsilon ? wind_dir : (tan_slope > kEpsilon ? slope_dir : normal));
    result.heading = heading;

    const float head_ros_mps = r0_mps * (1.0f + phi_mag);
    float u_eff_ft_min = 0.0f;
    if (phi_mag > 1.0e-6f && c > 1.0e-6f && b > 1.0e-6f) {
        const float scale = c * std::pow(beta_ratio, -e);
        if (scale > 1.0e-6f) {
            u_eff_ft_min = std::pow(phi_mag / scale, 1.0f / b);
        }
    }
    const float u_eff_mph = u_eff_ft_min / 88.0f;
    const float lw = ellipseLengthToBreadth(u_eff_mph, fuel.max_length_to_breadth);
    const float semi_major = 0.5f * (head_ros_mps + r0_mps);
    const float focus_offset = 0.5f * (head_ros_mps - r0_mps);
    const float semi_minor = std::max(1.0e-4f, semi_major / lw);
    const float cos_theta = std::clamp(dot(normal, heading), -1.0f, 1.0f);
    float surface_ros = (semi_minor * semi_minor) / std::max(1.0e-4f, semi_major - focus_offset * cos_theta);

    const double arrival_estimate = localArrivalEstimate(x, y);
    const double age_s = isFiniteArrival(arrival_estimate) ? std::max(0.0, sim_time_s_ - arrival_estimate) : 0.0;
    const float accel_tau = std::max(8.0f, fuel.acceleration_tau_s * std::exp(-0.18f * std::min(wind_speed_mps, 12.0f)));
    const float accel = std::clamp(1.0f - std::exp(-static_cast<float>(age_s) / accel_tau), 0.20f, 1.0f);
    surface_ros *= accel;

    const float chem_multiplier = std::exp(-0.42f * fuel.retardant_sensitivity * retardant_load);
    const float water_multiplier = 1.0f / (1.0f + 0.40f * fuel.water_sensitivity * water_load);
    surface_ros *= chem_multiplier * water_multiplier;

    float surface_intensity = (dead_load * fuel.heat_content_dead_kjpkg + live_load * fuel.heat_content_live_kjpkg)
        * fuel.flaming_consumption_fraction * surface_ros;

    const float barrier = std::clamp(dynamic_.barrier_strength[idx], 0.0f, 1.0f);
    const float breach_ratio = std::pow(
        std::clamp(surface_intensity / std::max(1.0f, fuel.line_breach_intensity_kwpm), 0.0f, 1.4f),
        std::max(1.0f, fuel.line_breach_exponent));
    const float effective_barrier = barrier * (1.0f - 0.55f * std::clamp(breach_ratio, 0.0f, 1.0f));
    const float barrier_multiplier = std::clamp(1.0f - effective_barrier, 0.0f, 1.0f);
    surface_ros *= barrier_multiplier;
    surface_intensity *= barrier_multiplier;

    result.surface_ros_mps = std::clamp(surface_ros, 0.0f, 18.0f);
    result.surface_intensity_kwpm = std::max(0.0f, surface_intensity);
    result.final_ros_mps = result.surface_ros_mps;
    result.final_intensity_kwpm = result.surface_intensity_kwpm;

    if (!config_.enable_crown_fire) {
        return result;
    }

    const float cbh = landscape_.canopy_base_height_m[idx];
    const float cbd = landscape_.canopy_bulk_density[idx];
    if (canopy_cover <= 0.08f || cbd <= 0.01f) {
        return result;
    }

    const float q_crit = crownInitiationIntensityKwM(cbh, fuel.foliar_moisture_pct);
    if (result.surface_intensity_kwpm < q_crit) {
        return result;
    }

    const float u10_kmh = std::max(0.0f, weather.wind_mps.length() / std::max(0.05f, wind_adj) * kMpsToKmH);
    const float m1_pct = 100.0f * std::clamp(effective_dead_m, 0.0f, 1.5f);
    const float crosa_m_min = 11.02f * std::pow(std::max(0.1f, u10_kmh), 0.90f)
        * std::pow(std::max(0.01f, cbd), 0.19f) * std::exp(-0.17f * m1_pct);
    const float r_active_threshold_m_min = 3.0f / std::max(0.01f, cbd);
    const float active_ratio = crosa_m_min / std::max(0.01f, r_active_threshold_m_min);
    const float crown_ros_mps = (active_ratio >= 1.0f ? crosa_m_min : crosa_m_min * std::exp(-active_ratio)) / 60.0f;
    const float cfb = std::clamp(active_ratio, 0.0f, 1.0f);

    result.crown_fraction_burned = cfb;
    result.final_ros_mps = std::clamp(std::max(result.surface_ros_mps,
        result.surface_ros_mps + (crown_ros_mps - result.surface_ros_mps) * cfb), 0.0f, 24.0f);

    const float canopy_load_kgpm2 = canopyAvailableLoadKgM2(fuel, canopy_cover, cbd);
    const float crown_intensity = cfb * canopy_load_kgpm2 * fuel.canopy_heat_content_kjpkg * result.final_ros_mps;
    result.final_intensity_kwpm = std::max(result.surface_intensity_kwpm, result.surface_intensity_kwpm + crown_intensity);

    return result;
}

void WildfireEngine::advanceFront(double dt_s) {
    Grid2D<float> next_phi = dynamic_.phi;
    Grid2D<double> next_arrival = dynamic_.arrival_time_s;
    Grid2D<float> next_burn_fraction = dynamic_.burn_fraction;
    Grid2D<float> next_intensity = dynamic_.fireline_intensity_kwpm;
    Grid2D<std::uint8_t> next_state = dynamic_.cell_state;

    const float dt = static_cast<float>(dt_s);
    const auto s = spec();

#ifdef WF_HAS_OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (long long tile_i = 0; tile_i < static_cast<long long>(active_tiles_.size()); ++tile_i) {
        const auto& tile = active_tiles_[static_cast<std::size_t>(tile_i)];
        const std::size_t x0 = static_cast<std::size_t>(tile.x) * config_.tile_cells;
        const std::size_t y0 = static_cast<std::size_t>(tile.y) * config_.tile_cells;
        const std::size_t x1 = std::min(s.width, x0 + config_.tile_cells);
        const std::size_t y1 = std::min(s.height, y0 + config_.tile_cells);

        for (std::size_t y = y0; y < y1; ++y) {
            for (std::size_t x = x0; x < x1; ++x) {
                const auto idx = dynamic_.phi.index(x, y);
                if (landscape_.burnable_mask[idx] == 0U) {
                    next_intensity[idx] = 0.0f;
                    continue;
                }

                const float phi0 = dynamic_.phi[idx];
                const bool burning = dynamic_.cell_state[idx] == static_cast<std::uint8_t>(CellState::Burning);
                if (std::abs(phi0) > config_.active_band_m && !burning) {
                    continue;
                }

                const auto grad = phiGradient(x, y);
                const float grad_mag = std::max(grad.length(), 0.15f);
                const auto normal = normalize(grad);
                const auto spread = computeSpread(x, y, normal);
                const float ros = spread.final_ros_mps;
                const float phi1 = phi0 - dt * ros * grad_mag;
                next_phi[idx] = phi1;

                if (phi0 > 0.0f && phi1 <= 0.0f) {
                    const float frac = phi0 / std::max(phi0 - phi1, 1.0e-5f);
                    next_arrival[idx] = std::min(next_arrival[idx], sim_time_s_ + std::clamp(frac, 0.0f, 1.0f) * dt_s);
                    next_state[idx] = static_cast<std::uint8_t>(CellState::Burning);
                    next_burn_fraction[idx] = std::max(next_burn_fraction[idx], 0.03f);
                }

                const bool burning_or_inside = (phi0 <= 0.0f) || (phi1 <= 0.0f) || burning;
                if (!burning_or_inside) {
                    continue;
                }

                const auto& fuel = fuel_catalog_.get(landscape_.fuel_model_id[idx]);
                const float burn_duration_s = std::max(1.0f, fuel.burn_duration_s);
                const float new_burn_fraction = std::clamp(dynamic_.burn_fraction[idx] + dt / burn_duration_s, 0.0f, 1.0f);
                next_burn_fraction[idx] = new_burn_fraction;

                const float residual = 1.0f - new_burn_fraction;
                next_intensity[idx] = spread.final_intensity_kwpm * residual;
                next_state[idx] = residual > 0.0f ? static_cast<std::uint8_t>(CellState::Burning)
                                                  : static_cast<std::uint8_t>(CellState::Burned);
            }
        }
    }

    dynamic_.phi = std::move(next_phi);
    dynamic_.arrival_time_s = std::move(next_arrival);
    dynamic_.burn_fraction = std::move(next_burn_fraction);
    dynamic_.fireline_intensity_kwpm = std::move(next_intensity);
    dynamic_.cell_state = std::move(next_state);
}

void WildfireEngine::generateSpottingEvents(double) {
    if (!config_.enable_spotting || sim_time_s_ + 1.0e-9 < next_spotting_time_s_) {
        return;
    }

    const auto s = spec();
    std::size_t emitted = 0;
    const std::uint64_t time_bucket = static_cast<std::uint64_t>(std::floor(sim_time_s_ / std::max(1.0, config_.spotting_interval_s)));

    for (const auto& tile : active_tiles_) {
        if (emitted >= config_.spotting_max_events_per_step) {
            break;
        }
        const std::size_t x0 = static_cast<std::size_t>(tile.x) * config_.tile_cells;
        const std::size_t y0 = static_cast<std::size_t>(tile.y) * config_.tile_cells;
        const std::size_t x1 = std::min(s.width, x0 + config_.tile_cells);
        const std::size_t y1 = std::min(s.height, y0 + config_.tile_cells);

        for (std::size_t y = y0; y < y1 && emitted < config_.spotting_max_events_per_step; ++y) {
            for (std::size_t x = x0; x < x1 && emitted < config_.spotting_max_events_per_step; ++x) {
                const auto idx = dynamic_.phi.index(x, y);
                if (dynamic_.cell_state[idx] != static_cast<std::uint8_t>(CellState::Burning)) {
                    continue;
                }
                const bool edge =
                    dynamic_.phi[dynamic_.phi.indexClamped(static_cast<int>(x) - 1, static_cast<int>(y))] > 0.0f ||
                    dynamic_.phi[dynamic_.phi.indexClamped(static_cast<int>(x) + 1, static_cast<int>(y))] > 0.0f ||
                    dynamic_.phi[dynamic_.phi.indexClamped(static_cast<int>(x), static_cast<int>(y) - 1)] > 0.0f ||
                    dynamic_.phi[dynamic_.phi.indexClamped(static_cast<int>(x), static_cast<int>(y) + 1)] > 0.0f;
                if (!edge) {
                    continue;
                }

                const auto fuel_id = landscape_.fuel_model_id[idx];
                if (!fuel_catalog_.contains(fuel_id)) {
                    continue;
                }
                const auto& fuel = fuel_catalog_.get(fuel_id);
                const auto grad = phiGradient(x, y);
                const auto spread = computeSpread(x, y, normalize(grad));
                const float intensity = spread.final_intensity_kwpm;
                if (intensity < config_.spotting_min_intensity_kwpm || fuel.spotting_potential <= 0.0f) {
                    continue;
                }

                const auto weather = weather_timeline_.empty() ? WeatherSample{} : weather_timeline_.sample(x, y, sim_time_s_);
                const float wind_speed = weather.wind_mps.length();
                if (wind_speed < 1.5f && spread.crown_fraction_burned < 0.2f) {
                    continue;
                }

                const float intensity_factor = std::clamp((intensity - config_.spotting_min_intensity_kwpm) / 6000.0f, 0.0f, 1.6f);
                const float wind_factor = std::clamp(wind_speed / 10.0f, 0.0f, 1.4f);
                const float event_prob = std::clamp(0.02f + 0.08f * fuel.spotting_potential * (0.4f + intensity_factor + 0.8f * wind_factor + 1.2f * spread.crown_fraction_burned), 0.0f, 0.40f);

                const std::uint64_t key = (static_cast<std::uint64_t>(idx) << 21) ^ (time_bucket * 0x9E3779B9ull);
                if (hashUnit(key) > event_prob) {
                    continue;
                }

                const float mean_distance = std::clamp(
                    25.0f + 0.03f * intensity + 55.0f * wind_speed + 180.0f * spread.crown_fraction_burned,
                    20.0f, config_.spotting_max_distance_m * 0.75f);
                const float sigma_ln = 0.42f;
                const float z = approxNormal(key + 11ull, key + 31ull);
                const float distance_m = std::clamp(
                    std::exp(std::log(std::max(1.0f, mean_distance)) - 0.5f * sigma_ln * sigma_ln + sigma_ln * z),
                    spec().cell_size_m, config_.spotting_max_distance_m);

                Vec2f dir = normalize(weather.wind_mps, spread.heading);
                const float angle_sigma = std::clamp(0.50f / std::max(1.0f, wind_speed), 0.08f, 0.45f);
                dir = normalize(rotateVec(dir, angle_sigma * approxNormal(key + 51ull, key + 71ull)), spread.heading);

                const Vec2f source = dynamic_.phi.cellCenter(x, y);
                const Vec2f landing = source + dir * distance_m;
                const auto landing_cell = dynamic_.phi.worldToCell(landing);
                if (!landing_cell) {
                    continue;
                }

                const auto lidx = dynamic_.phi.index(static_cast<std::size_t>(landing_cell->x), static_cast<std::size_t>(landing_cell->y));
                if (landscape_.burnable_mask[lidx] == 0U || dynamic_.cell_state[lidx] != static_cast<std::uint8_t>(CellState::Unburned)) {
                    continue;
                }

                const float ignition_moisture = moisture_.dead_1h[lidx];
                const float wetness_penalty = 0.45f * dynamic_.water_load[lidx] + 0.30f * dynamic_.retardant_load[lidx] + 0.50f * dynamic_.barrier_strength[lidx];
                const float ignition_prob = std::clamp(
                    0.15f + 0.35f * intensity_factor + 0.25f * spread.crown_fraction_burned + 0.18f * wind_factor
                        - 0.55f * ignition_moisture - wetness_penalty,
                    0.02f, 0.92f);

                if (hashUnit(key + 101ull) > ignition_prob) {
                    continue;
                }

                const float travel_s = distance_m / std::max(5.0f, wind_speed * 2.0f);
                submit(Command{
                    next_command_sequence_++,
                    IgnitePointCommand{
                        .apply_time_s = sim_time_s_ + travel_s,
                        .center_m = landing,
                        .radius_m = 0.55f * spec().cell_size_m,
                        .label = "spot-ignition"
                    }
                });
                ++emitted;
            }
        }
    }

    next_spotting_time_s_ = sim_time_s_ + config_.spotting_interval_s;
}

void WildfireEngine::reinitializePhi() {
    const auto s = spec();
    std::vector<float> dist(dynamic_.phi.size(), std::numeric_limits<float>::max());
    std::vector<std::uint8_t> inside(dynamic_.phi.size(), 0U);
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> pq;

    auto sign_at = [&](int x, int y) {
        const auto idx = dynamic_.phi.indexClamped(x, y);
        return dynamic_.phi[idx] <= 0.0f;
    };

    for (std::size_t y = 0; y < s.height; ++y) {
        for (std::size_t x = 0; x < s.width; ++x) {
            const auto idx = dynamic_.phi.index(x, y);
            if (landscape_.burnable_mask[idx] == 0U) {
                inside[idx] = 0U;
                continue;
            }
            inside[idx] = dynamic_.phi[idx] <= 0.0f ? 1U : 0U;
            bool interface_cell = false;
            interface_cell = interface_cell || (sign_at(static_cast<int>(x), static_cast<int>(y)) != sign_at(static_cast<int>(x) - 1, static_cast<int>(y)));
            interface_cell = interface_cell || (sign_at(static_cast<int>(x), static_cast<int>(y)) != sign_at(static_cast<int>(x) + 1, static_cast<int>(y)));
            interface_cell = interface_cell || (sign_at(static_cast<int>(x), static_cast<int>(y)) != sign_at(static_cast<int>(x), static_cast<int>(y) - 1));
            interface_cell = interface_cell || (sign_at(static_cast<int>(x), static_cast<int>(y)) != sign_at(static_cast<int>(x), static_cast<int>(y) + 1));
            if (interface_cell) {
                dist[idx] = 0.0f;
                pq.push(Node{0.0f, idx});
            }
        }
    }

    const std::array<int, 8> dx{{-1, 1, 0, 0, -1, -1, 1, 1}};
    const std::array<int, 8> dy{{0, 0, -1, 1, -1, 1, -1, 1}};
    const std::array<float, 8> dd{{1.0f, 1.0f, 1.0f, 1.0f, kSqrt2, kSqrt2, kSqrt2, kSqrt2}};

    while (!pq.empty()) {
        const auto node = pq.top();
        pq.pop();
        if (node.dist > dist[node.idx]) {
            continue;
        }

        const std::size_t x = node.idx % s.width;
        const std::size_t y = node.idx / s.width;
        for (std::size_t k = 0; k < dx.size(); ++k) {
            const int nx = static_cast<int>(x) + dx[k];
            const int ny = static_cast<int>(y) + dy[k];
            if (!dynamic_.phi.inBounds(nx, ny)) {
                continue;
            }
            const auto nidx = dynamic_.phi.index(static_cast<std::size_t>(nx), static_cast<std::size_t>(ny));
            if (landscape_.burnable_mask[nidx] == 0U) {
                continue;
            }
            const float candidate = node.dist + dd[k] * s.cell_size_m;
            if (candidate < dist[nidx]) {
                dist[nidx] = candidate;
                pq.push(Node{candidate, nidx});
            }
        }
    }

    for (std::size_t idx = 0; idx < dynamic_.phi.size(); ++idx) {
        if (landscape_.burnable_mask[idx] == 0U) {
            dynamic_.phi[idx] = kHugePhi;
            continue;
        }
        float d = std::isfinite(dist[idx]) ? dist[idx] : kHugePhi;
        if (std::isfinite(d)) {
            d = std::max(d, 0.05f * s.cell_size_m);
        }
        dynamic_.phi[idx] = inside[idx] != 0U ? -d : d;
    }
}

std::vector<FrontSample> WildfireEngine::extractFrontSamples() const {
    std::vector<FrontSample> out;
    const auto s = spec();
    out.reserve(active_tiles_.size() * 24U);

    for (const auto& tile : active_tiles_) {
        const std::size_t x0 = static_cast<std::size_t>(tile.x) * config_.tile_cells;
        const std::size_t y0 = static_cast<std::size_t>(tile.y) * config_.tile_cells;
        const std::size_t x1 = std::min(s.width, x0 + config_.tile_cells);
        const std::size_t y1 = std::min(s.height, y0 + config_.tile_cells);

        for (std::size_t y = y0; y < y1; ++y) {
            for (std::size_t x = x0; x < x1; ++x) {
                const auto idx = dynamic_.phi.index(x, y);
                if (dynamic_.cell_state[idx] != static_cast<std::uint8_t>(CellState::Burning) || dynamic_.phi[idx] > 0.0f) {
                    continue;
                }
                const bool edge =
                    dynamic_.phi[dynamic_.phi.indexClamped(static_cast<int>(x) - 1, static_cast<int>(y))] > 0.0f ||
                    dynamic_.phi[dynamic_.phi.indexClamped(static_cast<int>(x) + 1, static_cast<int>(y))] > 0.0f ||
                    dynamic_.phi[dynamic_.phi.indexClamped(static_cast<int>(x), static_cast<int>(y) - 1)] > 0.0f ||
                    dynamic_.phi[dynamic_.phi.indexClamped(static_cast<int>(x), static_cast<int>(y) + 1)] > 0.0f;
                if (edge) {
                    const auto spread = computeSpread(x, y, normalize(phiGradient(x, y)));
                    out.push_back({dynamic_.phi.cellCenter(x, y), dynamic_.fireline_intensity_kwpm[idx], spread.final_ros_mps});
                }
            }
        }
    }
    return out;
}

Bounds2f WildfireEngine::activeBounds() const {
    Bounds2f b;
    if (active_tiles_.empty()) {
        return b;
    }
    for (const auto& tile : active_tiles_) {
        const float x0 = spec().origin_m.x + static_cast<float>(tile.x) * static_cast<float>(config_.tile_cells) * spec().cell_size_m;
        const float y0 = spec().origin_m.y + static_cast<float>(tile.y) * static_cast<float>(config_.tile_cells) * spec().cell_size_m;
        const float x1 = x0 + static_cast<float>(config_.tile_cells) * spec().cell_size_m;
        const float y1 = y0 + static_cast<float>(config_.tile_cells) * spec().cell_size_m;
        b.expand({x0, y0});
        b.expand({x1, y1});
    }
    return b;
}

FrameDelta WildfireEngine::buildFrameDelta(bool include_tile_payloads) {
    auto applied_commands = std::move(recently_applied_commands_);
    recently_applied_commands_.clear();
    return composeFrameDelta(include_tile_payloads, applied_commands);
}

FrameDelta WildfireEngine::peekFrameDelta(bool include_tile_payloads) const {
    return composeFrameDelta(include_tile_payloads, recently_applied_commands_);
}

FrameDelta WildfireEngine::composeFrameDelta(
    bool include_tile_payloads,
    const std::vector<AppliedCommandInfo>& applied_commands) const {
    FrameDelta frame;
    frame.sim_time_s = sim_time_s_;
    frame.active_bounds_m = activeBounds();
    frame.front_samples = extractFrontSamples();
    frame.applied_commands = applied_commands;

    if (!include_tile_payloads) {
        return frame;
    }

    const auto s = spec();
    for (const auto& tile : active_tiles_) {
        const std::size_t x0 = static_cast<std::size_t>(tile.x) * config_.tile_cells;
        const std::size_t y0 = static_cast<std::size_t>(tile.y) * config_.tile_cells;
        const std::size_t width = std::min(config_.tile_cells, s.width - x0);
        const std::size_t height = std::min(config_.tile_cells, s.height - y0);

        TilePayload payload;
        payload.tile = tile;
        payload.width = width;
        payload.height = height;
        payload.phi.reserve(width * height);
        payload.burn_fraction.reserve(width * height);
        payload.intensity_kwpm.reserve(width * height);
        payload.retardant_load.reserve(width * height);
        payload.water_load.reserve(width * height);
        payload.barrier_strength.reserve(width * height);

        for (std::size_t y = y0; y < y0 + height; ++y) {
            for (std::size_t x = x0; x < x0 + width; ++x) {
                const auto idx = dynamic_.phi.index(x, y);
                payload.phi.push_back(dynamic_.phi[idx]);
                payload.burn_fraction.push_back(dynamic_.burn_fraction[idx]);
                payload.intensity_kwpm.push_back(dynamic_.fireline_intensity_kwpm[idx]);
                payload.retardant_load.push_back(dynamic_.retardant_load[idx]);
                payload.water_load.push_back(dynamic_.water_load[idx]);
                payload.barrier_strength.push_back(dynamic_.barrier_strength[idx]);
            }
        }

        frame.tiles.push_back(std::move(payload));
    }

    return frame;
}

SnapshotSummary WildfireEngine::summary() const {
    SnapshotSummary out;
    out.sim_time_s = sim_time_s_;
    out.active_tile_count = active_tiles_.size();
    out.active_fireline_length_m = static_cast<float>(extractFrontSamples().size()) * dynamic_.phi.cellSizeM();
    out.queued_command_count = command_queue_.size();

    const float cell_area_m2 = dynamic_.phi.cellSizeM() * dynamic_.phi.cellSizeM();
    std::size_t burning = 0;
    std::size_t burned = 0;
    std::size_t footprint = 0;
    for (std::size_t idx = 0; idx < dynamic_.cell_state.size(); ++idx) {
        if (dynamic_.cell_state[idx] == static_cast<std::uint8_t>(CellState::Burning)) {
            ++burning;
        } else if (dynamic_.cell_state[idx] == static_cast<std::uint8_t>(CellState::Burned)) {
            ++burned;
        }
        if (isFiniteArrival(dynamic_.arrival_time_s[idx])) {
            ++footprint;
        }
    }

    out.burning_cell_count = burning;
    out.burned_cell_count = burned;
    out.burned_area_acres = static_cast<float>(footprint) * cell_area_m2 / 4046.8564224f;
    return out;
}

} // namespace wf

```


### `examples/demo_main.cpp`

```cpp
#include "wf/engine.hpp"

#include <cmath>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>

namespace wf {

class ConsoleSink final : public IRealtimeSink {
public:
    void onFrame(const FrameDelta& frame) override {
        if (frame.front_samples.empty()) {
            return;
        }
        if (frame.sim_time_s - last_print_s_ < 60.0) {
            return;
        }
        last_print_s_ = frame.sim_time_s;

        float max_intensity = 0.0f;
        float max_ros = 0.0f;
        for (const auto& sample : frame.front_samples) {
            max_intensity = std::max(max_intensity, sample.intensity_kwpm);
            max_ros = std::max(max_ros, sample.ros_mps);
        }

        std::cout
            << "[frame] t=" << std::setw(6) << std::fixed << std::setprecision(1) << frame.sim_time_s
            << "s front_samples=" << frame.front_samples.size()
            << " tiles=" << frame.tiles.size()
            << " peak_intensity=" << std::setprecision(0) << max_intensity
            << " kW/m peak_ros=" << std::setprecision(2) << max_ros << " m/s\n";
    }

private:
    double last_print_s_ = -1.0e9;
};

LandscapeStatic makeLandscape(std::size_t width, std::size_t height, float cell_size_m) {
    LandscapeStatic landscape;
    landscape.fuel_model_id = Grid2D<std::uint16_t>(width, height, cell_size_m, 101);
    landscape.elevation_m = Grid2D<float>(width, height, cell_size_m, 1000.0f);
    landscape.slope_x = Grid2D<float>(width, height, cell_size_m, 0.0f);
    landscape.slope_y = Grid2D<float>(width, height, cell_size_m, 0.0f);
    landscape.canopy_cover = Grid2D<float>(width, height, cell_size_m, 0.1f);
    landscape.canopy_base_height_m = Grid2D<float>(width, height, cell_size_m, 2.0f);
    landscape.canopy_bulk_density = Grid2D<float>(width, height, cell_size_m, 0.04f);
    landscape.burnable_mask = Grid2D<std::uint8_t>(width, height, cell_size_m, 1);

    const float cx = 0.5f * static_cast<float>(width);
    const float cy = 0.5f * static_cast<float>(height);

    for (std::size_t y = 0; y < height; ++y) {
        for (std::size_t x = 0; x < width; ++x) {
            const auto idx = landscape.fuel_model_id.index(x, y);
            const float fx = static_cast<float>(x);
            const float fy = static_cast<float>(y);

            landscape.elevation_m[idx] = 900.0f + 0.8f * fx + 1.2f * fy
                + 35.0f * std::sin(0.03f * fx) * std::cos(0.02f * fy);

            const float ridge = std::sin(0.018f * fx) + 0.6f * std::cos(0.014f * fy);
            landscape.slope_x[idx] = 0.10f * std::cos(0.018f * fx) + 0.04f * ridge;
            landscape.slope_y[idx] = 0.08f * std::sin(0.014f * fy) + 0.02f * ridge;

            const float dx = (fx - cx) / static_cast<float>(width);
            const float dy = (fy - cy) / static_cast<float>(height);
            const float r2 = dx * dx + dy * dy;

            if (r2 < 0.030f) {
                landscape.fuel_model_id[idx] = 101; // grass
                landscape.canopy_cover[idx] = 0.06f;
                landscape.canopy_base_height_m[idx] = 0.5f;
                landscape.canopy_bulk_density[idx] = 0.01f;
            } else if (r2 < 0.070f) {
                landscape.fuel_model_id[idx] = 124; // grass-shrub
                landscape.canopy_cover[idx] = 0.15f;
                landscape.canopy_base_height_m[idx] = 1.0f;
                landscape.canopy_bulk_density[idx] = 0.03f;
            } else if (fx < 0.35f * static_cast<float>(width)) {
                landscape.fuel_model_id[idx] = 145; // shrub
                landscape.canopy_cover[idx] = 0.30f;
                landscape.canopy_base_height_m[idx] = 1.2f;
                landscape.canopy_bulk_density[idx] = 0.05f;
            } else if (fy > 0.62f * static_cast<float>(height)) {
                landscape.fuel_model_id[idx] = 188; // timber litter
                landscape.canopy_cover[idx] = 0.75f;
                landscape.canopy_base_height_m[idx] = 4.0f;
                landscape.canopy_bulk_density[idx] = 0.12f;
            } else if (fx > 0.70f * static_cast<float>(width)) {
                landscape.fuel_model_id[idx] = 203; // slash
                landscape.canopy_cover[idx] = 0.55f;
                landscape.canopy_base_height_m[idx] = 2.8f;
                landscape.canopy_bulk_density[idx] = 0.09f;
            } else {
                landscape.fuel_model_id[idx] = 163; // timber understory
                landscape.canopy_cover[idx] = 0.60f;
                landscape.canopy_base_height_m[idx] = 3.0f;
                landscape.canopy_bulk_density[idx] = 0.10f;
            }

            if ((x > width / 2 - 3 && x < width / 2 + 3) || (y > height / 3 - 2 && y < height / 3 + 2)) {
                landscape.burnable_mask[idx] = 0;
                landscape.fuel_model_id[idx] = 0;
                landscape.canopy_cover[idx] = 0.0f;
                landscape.canopy_base_height_m[idx] = 0.0f;
                landscape.canopy_bulk_density[idx] = 0.0f;
            }
        }
    }

    return landscape;
}

WeatherTimeline makeWeather(std::size_t width, std::size_t height, float cell_size_m) {
    auto makeField = [&](float value) {
        return Grid2D<float>(width, height, cell_size_m, value);
    };

    WeatherTimeline timeline;
    std::vector<WeatherKeyframe> frames;

    WeatherKeyframe a;
    a.time_s = 0.0;
    a.wind_u_mps = makeField(5.5f);
    a.wind_v_mps = makeField(1.5f);
    a.temp_c = makeField(31.0f);
    a.rh_pct = makeField(20.0f);
    a.precip_mmph = makeField(0.0f);
    frames.push_back(a);

    WeatherKeyframe b;
    b.time_s = 900.0;
    b.wind_u_mps = makeField(7.5f);
    b.wind_v_mps = makeField(2.5f);
    b.temp_c = makeField(33.0f);
    b.rh_pct = makeField(16.0f);
    b.precip_mmph = makeField(0.0f);
    frames.push_back(b);

    WeatherKeyframe c;
    c.time_s = 1800.0;
    c.wind_u_mps = makeField(4.0f);
    c.wind_v_mps = makeField(6.5f);
    c.temp_c = makeField(29.0f);
    c.rh_pct = makeField(24.0f);
    c.precip_mmph = makeField(0.0f);
    frames.push_back(c);

    timeline.setFrames(std::move(frames));
    return timeline;
}

} // namespace wf

int main() {
    using namespace wf;

    const std::size_t width = 240;
    const std::size_t height = 240;
    const float cell_size_m = 20.0f;

    EngineConfig config;
    config.cell_size_m = cell_size_m;
    config.tile_cells = 48;
    config.active_band_m = 120.0f;
    config.max_dt_s = 4.0;
    config.enable_crown_fire = true;
    config.enable_spotting = true;
    config.stream_tile_payloads = false;
    config.target_publish_interval_s = 10.0;
    config.spotting_interval_s = 8.0;
    config.spotting_max_events_per_step = 24;

    WildfireEngine engine(config);
    engine.loadLandscape(makeLandscape(width, height, cell_size_m));
    engine.loadFuelCatalog(FuelCatalog::makeApproximateFBFM40Catalog());
    engine.setWeatherTimeline(makeWeather(width, height, cell_size_m));
    engine.attachRealtimeSink(std::make_shared<ConsoleSink>());

    engine.initializeFromIgnitions({
        Ignition{{1500.0f, 1600.0f}, 60.0f, 0.0},
        Ignition{{1650.0f, 1660.0f}, 40.0f, 0.0}
    });

    engine.submit(DozerLineCommand{
        .apply_time_s = 240.0,
        .line = Polyline{{{2300.0f, 900.0f}, {2300.0f, 2700.0f}}, 40.0f},
        .barrier_strength = 0.92f,
        .effectiveness_decay_s = 6.0f * 3600.0f,
        .label = "dozer-east-line"
    });

    engine.submit(RetardantDropCommand{
        .apply_time_s = 420.0,
        .track = Polyline{{{900.0f, 1900.0f}, {2600.0f, 1900.0f}}, 80.0f},
        .coverage_level = 0.95f,
        .decay_half_life_s = 14.0f * 3600.0f,
        .label = "retardant-main-drop"
    });

    engine.submit(HoseLineCommand{
        .apply_time_s = 620.0,
        .line = Polyline{{{1200.0f, 1450.0f}, {1800.0f, 1750.0f}}, 45.0f},
        .water_load = 1.1f,
        .decay_half_life_s = 30.0f * 60.0f,
        .label = "hose-anchor"
    });

    engine.submit(IgniteLineCommand{
        .apply_time_s = 540.0,
        .line = Polyline{{{2450.0f, 1300.0f}, {2450.0f, 2100.0f}}, 25.0f},
        .label = "tactical-burnout"
    });

    engine.advanceTo(720.0);

    const auto s = engine.summary();
    std::cout
        << "\nSummary:\n"
        << "  sim time: " << s.sim_time_s << " s\n"
        << "  active tiles: " << s.active_tile_count << "\n"
        << "  burning cells: " << s.burning_cell_count << "\n"
        << "  burned cells: " << s.burned_cell_count << "\n"
        << "  burned area: " << s.burned_area_acres << " acres\n"
        << "  fireline length: " << s.active_fireline_length_m << " m\n"
        << "  queued commands: " << s.queued_command_count << "\n";

    return 0;
}

```

