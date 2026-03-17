# Dependency License And Telemetry Audit

Date: 2026-03-17

This is an engineering audit of the repo's dependency surface and outbound-network behavior. It is not a legal opinion.

The goal of this audit is narrower than "prove every downstream distribution is safe in every jurisdiction." The goal is to answer the practical release question for this repo: can `wildfiresim` be shipped as part of an MIT-licensed end product, and what dependencies or tools still create license or data-egress concerns?

## Executive Summary

- The core C++ engine, bridge, tests, examples, and managed scripts are clean from a dependency-license perspective. The repo does not vendor third-party C++ libraries, and the authored code has no hidden analytics or telemetry path.
- The optional Python GIS stack is mostly permissive, but it is not "zero-obligation." The resolved Windows environment includes `certifi` under `MPL-2.0`, and the `rasterio` wheel bundles GDAL and other native libraries. That is still compatible with an MIT-licensed product in the usual case, but it requires third-party notices if redistributed.
- The Unreal client is the major blocker for a "the entire shipped product is MIT" story. The repo-owned Unreal code can be yours, but the engine/toolchain dependency is governed by Epic's Unreal Engine EULA, not an MIT-compatible open-source license.
- The repo now has a top-level MIT [`../../LICENSE`](../../LICENSE) plus [`../../THIRD_PARTY_NOTICES.md`](../../THIRD_PARTY_NOTICES.md), so the remaining release-scope issue is no longer "missing license" but keeping the Unreal boundary and optional GIS obligations explicit.
- Repo-owned outbound network behavior is explicit and bounded:
  - `scripts/install_gis_deps.ps1` installs from the active Python package index
  - live weather prep talks to NOAA NOMADS only when the live download path is selected
  - live LANDFIRE prep talks to USGS LFPS only when the live path is selected
  - bridge and Unreal networking are point-to-point socket transports, not telemetry
- Toolchain telemetry exists outside repo code:
  - PowerShell 7 has startup telemetry plus update-check traffic unless disabled
  - Visual Studio collects diagnostic and usage data under Microsoft's tooling policies
  - Unreal crash reporting behavior depends on the engine build/defaults; this repo does not configure project-level analytics, but Epic-side reporting behavior is still an engine concern

## Audit Method

Local repo inventory:

- build graph and linked libraries from [`../../CMakeLists.txt`](../../CMakeLists.txt)
- Python dependency declarations from [`../../requirements-gis.txt`](../../requirements-gis.txt) and [`../../scripts/install_gis_deps.ps1`](../../scripts/install_gis_deps.ps1)
- Unreal dependency declarations from [`../../ue_client/WildfireUEClient.uproject`](../../ue_client/WildfireUEClient.uproject) and [`../../ue_client/Source/WildfireUEClient/WildfireUEClient.Build.cs`](../../ue_client/Source/WildfireUEClient/WildfireUEClient.Build.cs)
- CI dependency surface from [`../../.github/workflows/windows-cmake.yml`](../../.github/workflows/windows-cmake.yml)
- repo-owned outbound network/search surface from:
  - [`../../tools/prepare_weather_gfs_nomads.py`](../../tools/prepare_weather_gfs_nomads.py)
  - [`../../tools/prepare_weather_hrrr_nomads.py`](../../tools/prepare_weather_hrrr_nomads.py)
  - [`../../tools/prepare_landscape_landfire_lfps.py`](../../tools/prepare_landscape_landfire_lfps.py)
  - [`../../src/net.cpp`](../../src/net.cpp)
  - [`../../src/bridge.cpp`](../../src/bridge.cpp)
  - [`../../tools/wf_protocol_client_main.cpp`](../../tools/wf_protocol_client_main.cpp)
  - [`../../ue_client/Source/WildfireUEClient/Private/WildfireNetworkClient.cpp`](../../ue_client/Source/WildfireUEClient/Private/WildfireNetworkClient.cpp)

Resolved dependency evidence:

- the active validated Windows Python environment behind `scripts/install_gis_deps.ps1` was inspected via `importlib.metadata`
- the resolved interpreter on this machine is an Anaconda-packaged Python 3.13.5, but Anaconda is not a repo requirement and should not be treated as a product dependency by default
- the resolved `rasterio` install reports GDAL `3.10.3`

External source verification:

- official vendor or project documentation was used for licenses, bundled-binary notes, and telemetry behavior

## Dependency Inventory And Findings

### Core Engine And Native Build

Declared in [`../../CMakeLists.txt`](../../CMakeLists.txt):

- C++20 standard library
- optional OpenMP via `find_package(OpenMP)`
- `ws2_32` on Windows

Audit result:

- No vendored third-party C++ library is shipped in-repo.
- No `FetchContent`, submodules, vendored SDK directories, `vcpkg`, `conan`, or other package-manager manifests are present.
- This is the cleanest part of the tree for an MIT release.

MIT compatibility:

- Green.

Telemetry / phone-home:

- None in the core engine itself.
- Network code in [`../../src/net.cpp`](../../src/net.cpp) and [`../../src/bridge.cpp`](../../src/bridge.cpp) is ordinary TCP transport for the bridge and clients, not telemetry.

### Optional Python GIS Stack

Declared in [`../../requirements-gis.txt`](../../requirements-gis.txt):

- `rasterio>=1.4,<1.5`

Installed in the validated Windows environment used by the managed GIS scripts:

- `rasterio 1.4.4` - BSD
- `numpy 2.1.3` - BSD
- `affine 2.4.0` - BSD
- `attrs 24.3.0` - MIT
- `certifi 2025.4.26` - MPL-2.0
- `click 8.1.8` - BSD
- `click-plugins 1.1.1.2` - BSD
- `cligj 0.7.2` - BSD
- `pyparsing 3.2.0` - MIT
- `colorama 0.4.6` - BSD on Windows via `click`

Important nuance:

- `rasterio` is permissively licensed, but its own installation docs state that binary distributions include GDAL and its own dependencies and that some bundled dependencies may carry less permissive terms than Rasterio's BSD terms.
- The local Windows install confirms that the wheel bundles native libraries under `rasterio.libs/` and ships license material under `rasterio-1.4.4.dist-info/licenses/` plus `rasterio/gdal_data/LICENSE.TXT`.

MIT compatibility:

- Yellow, not red.
- This stack is still commonly usable alongside an MIT-licensed product, but if you redistribute the optional GIS environment, wheel set, or packaged binaries, you should ship a third-party notice bundle and specifically account for:
  - `certifi` under `MPL-2.0`
  - Rasterio's bundled native-library notices

Telemetry / phone-home:

- I found no analytics or telemetry SDK in the repo's Python tooling.
- Repo-owned Python network traffic is explicit:
  - [`../../scripts/install_gis_deps.ps1`](../../scripts/install_gis_deps.ps1) calls `python -m pip install`, which contacts the configured package index
  - the weather and LFPS prep tools use `urllib` only for their documented live download/service paths
- The repo uses `rasterio` against local files and generated manifests; it does not use Rasterio/GDAL to open remote datasets in normal workflows.

### Unreal Client

Declared in:

- [`../../ue_client/WildfireUEClient.uproject`](../../ue_client/WildfireUEClient.uproject)
- [`../../ue_client/Source/WildfireUEClient/WildfireUEClient.Build.cs`](../../ue_client/Source/WildfireUEClient/WildfireUEClient.Build.cs)
- [`../../scripts/build_unreal_client.ps1`](../../scripts/build_unreal_client.ps1)
- [`../../scripts/smoke_unreal_client.ps1`](../../scripts/smoke_unreal_client.ps1)

Repo-owned dependency surface:

- one repo module
- built-in engine modules only: `Core`, `CoreUObject`, `DeveloperSettings`, `Engine`, `Json`, `JsonUtilities`, `InputCore`, `Networking`, `Sockets`
- no project-level analytics SDK, EOS module, browser module, plugin marketplace dependency, or custom telemetry integration is configured in repo code or project config

MIT compatibility:

- Red for a product that ships the Unreal client as part of "the MIT end product."
- The repo-owned client code can be dual-licensed or MIT-licensed by you, but the engine/toolchain itself is under Epic's Unreal Engine EULA rather than an MIT-compatible OSS license.
- Practical implication: if `v1` means "ship the whole repo, including `ue_client/`, as an MIT product," this is not clean.
- If `v1` means "ship the core wildfire engine/tooling under MIT, and keep the Unreal client as an optional non-MIT demo/integration surface," that is still viable.

Telemetry / phone-home:

- The repo itself does not configure project analytics.
- The smoke workflow in [`../../scripts/smoke_unreal_client.ps1`](../../scripts/smoke_unreal_client.ps1) talks only to the local bridge on loopback.
- Epic-side behavior is still an engine concern:
  - official Unreal crash-reporting docs describe crash-report upload behavior and defaults that depend on engine build/distribution
  - this repo does not explicitly disable crash reporting in the managed Unreal scripts

### Development Toolchain And CI

Observed toolchain surface:

- PowerShell 7 for managed scripts
- Visual Studio 2022/MSBuild plus bundled `cmake.exe` / `ctest.exe`
- CMake
- GitHub Actions CI with `actions/checkout@v4`

MIT compatibility:

- CMake is permissive and not a blocker.
- PowerShell itself is MIT-licensed, but it is a development tool, not a runtime dependency of the engine artifacts.
- Visual Studio is proprietary tooling; that is normal for the build environment, but it is not part of a clean "everything shipped is MIT" story if you planned to redistribute the toolchain itself.
- CI actions are build infrastructure, not product runtime dependencies.

Telemetry / phone-home:

- PowerShell:
  - official docs expose `POWERSHELL_TELEMETRY_OPTOUT`
  - update notifications query an online service unless disabled
- Visual Studio:
  - Microsoft documents diagnostic-data handling and privacy controls for Visual Studio
- CI:
  - GitHub-hosted CI obviously communicates with GitHub services, but that is not product telemetry

## Repo-Owned Outbound Network Behavior

I found no hidden "phone-home" behavior in authored repo code.

The explicit outbound surfaces are:

- package install traffic via [`../../scripts/install_gis_deps.ps1`](../../scripts/install_gis_deps.ps1)
- optional live weather download traffic:
  - [`../../tools/prepare_weather_gfs_nomads.py`](../../tools/prepare_weather_gfs_nomads.py)
  - [`../../tools/prepare_weather_hrrr_nomads.py`](../../tools/prepare_weather_hrrr_nomads.py)
- optional live LANDFIRE service traffic:
  - [`../../tools/prepare_landscape_landfire_lfps.py`](../../tools/prepare_landscape_landfire_lfps.py)
- point-to-point bridge/client sockets:
  - [`../../src/net.cpp`](../../src/net.cpp)
  - [`../../tools/wf_protocol_client_main.cpp`](../../tools/wf_protocol_client_main.cpp)
  - [`../../ue_client/Source/WildfireUEClient/Private/WildfireNetworkClient.cpp`](../../ue_client/Source/WildfireUEClient/Private/WildfireNetworkClient.cpp)

Important defaults:

- the managed NOMADS wrappers keep the default path offline and reproducible; live NOAA downloads are opt-in
- the managed LFPS wrapper defaults to the checked-in archive fixture; live LFPS submit/status/download is opt-in
- the Unreal smoke path uses loopback (`127.0.0.1`) against the locally launched bridge

## Blocking Findings For An MIT `v1`

1. Shipping the Unreal-based client as part of a product marketed as wholly MIT is still not clean because Unreal Engine is EULA-governed.

## Non-Blocking But Real Compliance Work

1. If you redistribute the optional Python GIS environment or package those binaries into a release, keep [`../../THIRD_PARTY_NOTICES.md`](../../THIRD_PARTY_NOTICES.md) with that bundle and include Rasterio's bundled wheel license files in the redistributed payload.
2. Treat `certifi`'s `MPL-2.0` license as a real notice obligation.
3. If you care about minimizing local-tool telemetry during development, document and use:
   - `POWERSHELL_TELEMETRY_OPTOUT=1`
   - `POWERSHELL_UPDATECHECK=Off`
4. If you want the cleanest licensing story for the optional GIS workflow, prefer documenting generic CPython plus `pip` rather than relying on a prebuilt Anaconda environment.

## Recommended Release Policy

If the goal is a clean MIT `v1`, the safest scope is:

- core engine library
- native bridge/protocol tools
- tests, examples, docs, and data fixtures
- optional Python GIS prep workflows only if accompanied by [`../../THIRD_PARTY_NOTICES.md`](../../THIRD_PARTY_NOTICES.md) plus the relevant bundled wheel license files

Keep this out of the MIT claim unless you are intentionally shipping under different terms:

- `ue_client/`
- Unreal Engine binaries/toolchain

## External Sources Consulted

- Rasterio installation docs: <https://rasterio.readthedocs.io/en/stable/installation.html>
- GDAL license: <https://gdal.org/en/stable/license.html>
- PROJ about/licensing: <https://proj.org/en/stable/about.html>
- NumPy license: <https://numpy.org/doc/stable/license.html>
- CMake licensing: <https://cmake.org/licensing/>
- PowerShell license: <https://github.com/PowerShell/PowerShell/blob/master/LICENSE.txt>
- PowerShell environment variables: <https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_environment_variables?view=powershell-7.5>
- PowerShell update notifications: <https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_update_notifications?view=powershell-7.5>
- Visual Studio diagnostic data / privacy controls: <https://learn.microsoft.com/en-us/visualstudio/ide/reference/data-subject-requests-visual-studio?view=vs-2022>
- Visual Studio 2022 Community licensing landing page: <https://visualstudio.microsoft.com/license-terms/vs2022-ga-community/>
- Unreal Engine EULA: <https://www.unrealengine.com/en-US/eula/unreal>
- Unreal crash reporting docs: <https://dev.epicgames.com/documentation/en-us/unreal-engine/crash-reporting-in-unreal-engine>
