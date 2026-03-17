# Dependency License And Telemetry Audit Plan

## Overview

This slice audits the repo's dependency surface for two release-readiness questions:

1. Can the project be part of an MIT-licensed end product?
2. Which dependencies or toolchain components perform outbound network activity, telemetry, or other data egress?

The output of this slice is a stable audit document plus a refreshed handoff that records the concrete blockers and non-blocking obligations.

## Scope

Included:

- repo-local dependency declarations across CMake, Python, Unreal, and CI
- resolved Windows Python GIS dependencies used by the managed scripts
- repo-owned outbound network behavior in authored C++, Python, PowerShell, and Unreal code
- official-source verification for license posture and known telemetry/update behavior of key external tools
- a stable repo document summarizing the findings

Deferred:

- a full legal review of every binary bundled inside every transitive wheel or engine distribution
- writing a top-level project `LICENSE` file
- shipping a final `THIRD_PARTY_NOTICES` bundle
- modifying local toolchain telemetry defaults

Excluded:

- generated build artifacts and output trees
- a line-by-line audit of Unreal Engine source outside the repo-owned client module
- historical third-party source provenance that is not a runtime, build, or packaging dependency

## Design Decisions And Rationale

- Treat the audit as an engineering/compliance input, not a legal opinion.
- Separate repo-owned outbound network behavior from third-party tool telemetry so the user can distinguish hidden product behavior from external-tool defaults.
- Use the actual validated Windows Python environment for the optional GIS stack because `requirements-gis.txt` alone is too coarse for a meaningful audit.
- Keep Unreal called out explicitly rather than folding it into "toolchain" because it is the likely blocker for any whole-product MIT claim.

## Implementation Details With Concrete File Paths

- inventory build/runtime declarations from [`../CMakeLists.txt`](../CMakeLists.txt), [`../requirements-gis.txt`](../requirements-gis.txt), [`../ue_client/WildfireUEClient.uproject`](../ue_client/WildfireUEClient.uproject), [`../ue_client/Source/WildfireUEClient/WildfireUEClient.Build.cs`](../ue_client/Source/WildfireUEClient/WildfireUEClient.Build.cs), and [`.github/workflows/windows-cmake.yml`](../.github/workflows/windows-cmake.yml)
- inspect repo-owned network behavior in [`../src/net.cpp`](../src/net.cpp), [`../src/bridge.cpp`](../src/bridge.cpp), [`../tools/prepare_weather_gfs_nomads.py`](../tools/prepare_weather_gfs_nomads.py), [`../tools/prepare_weather_hrrr_nomads.py`](../tools/prepare_weather_hrrr_nomads.py), [`../tools/prepare_landscape_landfire_lfps.py`](../tools/prepare_landscape_landfire_lfps.py), [`../tools/wf_protocol_client_main.cpp`](../tools/wf_protocol_client_main.cpp), and [`../ue_client/Source/WildfireUEClient/Private/WildfireNetworkClient.cpp`](../ue_client/Source/WildfireUEClient/Private/WildfireNetworkClient.cpp)
- record the stable findings in [`dependency_license_and_telemetry_audit.md`](dependency_license_and_telemetry_audit.md)
- update [`README.md`](README.md) and [`../AGENTS.md`](../AGENTS.md) so the audit remains discoverable after compaction

## Testing Strategy

- verify dependency inventory locally with `rg`, `find`, and targeted file reads
- inspect the resolved Windows Python GIS environment via `importlib.metadata`
- confirm no untracked vendored notice/license bundles exist in the repo tree
- verify high-stakes license and telemetry claims against official vendor/project docs
- run `git diff --check` after doc updates

## Implementation Checklist

- [x] Inventory direct dependency declarations across build, Python, Unreal, and CI surfaces
- [x] Inspect the resolved Windows Python GIS dependency set and bundled Rasterio/GDAL evidence
- [x] Audit repo-owned outbound network behavior for hidden telemetry or phone-home paths
- [x] Verify key license and telemetry claims from official external documentation
- [x] Write a stable dependency license and telemetry audit doc
- [x] Update docs index and live handoff references

## Documentation Updates

- add [`dependency_license_and_telemetry_audit.md`](dependency_license_and_telemetry_audit.md)
- update [`docs/README.md`](README.md) to point at the stable audit doc
- update [`../AGENTS.md`](../AGENTS.md) current workstream and current handoff

## Current Status

Completed as a docs-only audit slice.

Checkpoint commit:

- `fcf33e5` (`Add dependency license and telemetry audit`)

Key findings:

- the repo does not vendor third-party native libraries in-tree
- the optional GIS stack is mostly permissive but still carries redistribution obligations
- there is no hidden repo telemetry path
- Unreal is the main blocker for any whole-product MIT claim
- the repo still needs its own top-level `LICENSE` file before it can actually be released as MIT

## Validation Evidence

- local dependency inventory completed across CMake, Python, Unreal, CI, and repo-owned network surfaces
- resolved Windows Python GIS environment inspected through `importlib.metadata`
- no `LICENSE`, `COPYING`, `NOTICE`, `THIRD_PARTY`, vendored SDK, `conan`, `vcpkg`, `pyproject`, `package.json`, or submodule dependency surfaces were found beyond the declared ones already documented
- official docs consulted for Rasterio, GDAL, PROJ, NumPy, CMake, PowerShell, Visual Studio, and Unreal
- `git diff --check`: passed
