# Third-Party Notices

This repository now ships with a top-level [`LICENSE`](LICENSE) under MIT for repository-authored source code, scripts, and documentation unless a file or directory says otherwise.

This notice file makes the important boundary explicit: some tools, engines, and optional dependencies used with `wildfiresim` are not relicensed by that MIT grant.

This is an engineering-facing notice summary, not a legal opinion.

## Repo Boundary

- No third-party C++ source library is vendored into the core engine tree.
- The native engine, bridge, tests, examples, and managed scripts are repo-authored code.
- The repo-owned Unreal client source under [`ue_client/`](ue_client/) is also repository-authored code, but it only works against a separately installed Unreal Engine toolchain and runtime.

## Unreal Engine Boundary

`ue_client/` is not a copy of Unreal Engine.

- The repo-owned Unreal client code in [`ue_client/`](ue_client/) is part of this repository.
- Unreal Engine itself is not included in this repository and is not relicensed by this repository's MIT license.
- Building or running [`ue_client/`](ue_client/) requires a separate Unreal Engine installation from Epic and is subject to Epic's license terms.
- If you want a clean MIT release bundle, treat Unreal Engine and any Unreal-built packaged client as a separate distribution surface with separate licensing.

Relevant repo docs:

- [`README.md`](README.md)
- [`docs/reference/unreal_client.md`](docs/reference/unreal_client.md)
- [`docs/reference/dependency_license_and_telemetry_audit.md`](docs/reference/dependency_license_and_telemetry_audit.md)

## Optional Python GIS Dependencies

These dependencies are only needed for the optional GIS-backed landscape and weather preprocessing workflows driven by [`requirements-gis.txt`](requirements-gis.txt) and [`scripts/install_gis_deps.ps1`](scripts/install_gis_deps.ps1).

The validated Windows environment used during the audit resolved the following packages:

| Component | Resolved version | License |
| --- | --- | --- |
| rasterio | 1.4.4 | BSD |
| numpy | 2.1.3 | BSD |
| affine | 2.4.0 | BSD |
| attrs | 24.3.0 | MIT |
| certifi | 2025.4.26 | MPL-2.0 |
| click | 8.1.8 | BSD |
| click-plugins | 1.1.1.2 | BSD |
| cligj | 0.7.2 | BSD |
| pyparsing | 3.2.0 | MIT |
| colorama | 0.4.6 | BSD |

Important redistribution note:

- `rasterio` Windows wheels may bundle additional native libraries, including GDAL and related dependencies.
- If you redistribute the optional GIS environment or package binaries from it, include the license files shipped with the installed wheel and bundled data.
- The validated Windows install exposed license material at:
  - `rasterio-1.4.4.dist-info/licenses/`
  - `rasterio/gdal_data/LICENSE.TXT`

The stable audit and follow-up guidance live in:

- [`docs/reference/dependency_license_and_telemetry_audit.md`](docs/reference/dependency_license_and_telemetry_audit.md)

## External Tools And Services Not Relicensed By This Repo

These tools may be used to build, test, or exercise the repo, but they are not bundled here under MIT by virtue of this repository license:

- Unreal Engine 5.7: Epic license terms
- Visual Studio 2022 / MSBuild: Microsoft license terms
- CMake: BSD-3-Clause
- PowerShell 7: MIT
- GitHub Actions infrastructure such as `actions/checkout@v4`: GitHub service/action terms

## Telemetry And Outbound Network Summary

The repository's own outbound network behavior is explicit and limited:

- `scripts/install_gis_deps.ps1` installs Python GIS packages from the configured package index
- the live NOMADS weather workflows contact NOAA only when the live-download path is selected
- the live LFPS workflow contacts USGS LFPS only when the live path is selected
- the bridge and Unreal client socket layers are point-to-point transport paths, not analytics or telemetry

Third-party tools may still have their own diagnostics, update checks, or crash-report behavior. See:

- [`docs/reference/dependency_license_and_telemetry_audit.md`](docs/reference/dependency_license_and_telemetry_audit.md)
