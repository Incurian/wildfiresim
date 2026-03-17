# Code Comment Audit Plan

## Overview

Audit authored code comments across the core engine, bridge/protocol layers, provider tools, scripts, tests, and Unreal client. Fix stale wording, remove low-value comments, and add succinct explanations where behavior is subtle enough to be misread during maintenance.

## Scope

Included:

- comment semantics in authored C++, Python, PowerShell, and Unreal code
- missing comments in non-obvious public API or implementation seams
- removal of clearly low-value comments

Deferred:

- broader API reference expansion beyond the specific gaps found in this audit
- doc-site or README restructuring

Excluded:

- generated Unreal files and build artifacts
- behavior changes, refactors, or model tuning

## Design Decisions And Rationale

- Prefer sparse, high-value comments over broad narration.
- Document semantics that are easy to misread as bugs:
  - consumptive `buildFrameDelta()` behavior
  - bridge `latest_only` delivery semantics
  - deterministic spotting randomness
  - Arc ASCII origin flips
  - provider fallback behavior in weather and LFPS tooling
  - Unreal latest-only, smoke-mode, and handshake behavior
- Remove trivial comments that do not add information.

## Implementation Details

- Core engine and bridge:
  - `include/wf/engine.hpp`
  - `include/wf/snapshot.hpp`
  - `include/wf/streaming.hpp`
  - `include/wf/commands.hpp`
  - `include/wf/bridge.hpp`
  - `include/wf/protocol.hpp`
  - `src/engine.cpp`
  - `src/bridge.cpp`
  - `src/protocol.cpp`
  - `src/net.cpp`
  - `src/ingest.cpp`
  - `src/scenario_prep.cpp`
  - `src/weather.cpp`
- Tools and scripts:
  - `tools/prepare_landscape_geotiff.py`
  - `tools/prepare_landscape_landfire_bundle.py`
  - `tools/prepare_landscape_landfire_lfps.py`
  - `tools/prepare_weather_gfs_nomads.py`
  - `tools/prepare_weather_grib.py`
  - `tools/prepare_weather_hrrr_nomads.py`
  - `tools/prepare_weather_raster.py`
  - `scripts/install_gis_deps.ps1`
  - `scripts/prepare_landscape_landfire_lfps.ps1`
  - `scripts/prepare_weather_gfs_nomads.ps1`
  - `scripts/prepare_weather_hrrr_nomads.ps1`
- Unreal client:
  - `ue_client/Source/WildfireUEClient/Public/WildfireClientSettings.h`
  - `ue_client/Source/WildfireUEClient/Public/WildfireClientSubsystem.h`
  - `ue_client/Source/WildfireUEClient/Public/WildfireNetworkClient.h`
  - `ue_client/Source/WildfireUEClient/Private/WildfireClientSubsystem.cpp`
  - `ue_client/Source/WildfireUEClient/Private/WildfireNetworkClient.cpp`
  - `ue_client/Source/WildfireUEClient/Private/WildfireProtocol.cpp`
  - `ue_client/Source/WildfireUEClient/Private/WildfireRenderActor.cpp`
- Low-value cleanup:
  - `tests/test_fuel_catalog.cpp`

## Testing Strategy

- Run `git diff --check` to catch malformed edits or whitespace issues.
- Do not rerun the full build/test surface unless the audit accidentally changes code semantics; this slice is comment-only.

## Implementation Checklist

- [x] Audit authored code comments across core C++, tools/scripts, and Unreal client code
- [x] Add missing comments where semantics were easy to misread
- [x] Tighten or replace stale headings/comments
- [x] Remove low-value trivial comments found during the pass
- [x] Validate with `git diff --check`
- [x] Update `AGENTS.md` with the plan and current handoff

## Documentation Updates

- Record this slice in `AGENTS.md`
- Add this focused plan under `docs/`

## Validation Evidence

- `git diff --check`
