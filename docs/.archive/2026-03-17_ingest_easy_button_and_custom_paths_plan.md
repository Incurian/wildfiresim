# Ingest Easy Button And Custom Paths Plan

## Overview

This slice turns the ingest audit into a user-facing workflow cleanup.

The goal is not to redesign the runtime ingest seam. The goal is to make the existing seam easier to reach through two explicit paths for each major ingest area:

- canonical-source easy buttons for the normal provider-backed path
- custom-data easy paths for user-supplied data

This slice focuses on fuelmaps and terrain through the landscape package workflow, plus weather through the existing runtime weather seam.

## Prioritized Gap List

### Must Fix

1. There is no single user-facing workflow doc that presents canonical and custom ingest as paired choices.
2. Custom fuelmap and terrain ingest still pushes users toward manual manifest authoring unless their data already looks like the checked-in fixtures.
3. Canonical and custom ingest entrypoints are spread across many scripts, so users must already understand the repo's internal layering before they can choose the right path.

### Nice To Have

1. Weather custom ingest should have a single high-level entrypoint instead of making users pick between several lower-level prep scripts.
2. Canonical provider entrypoints should be grouped under obvious top-level wrappers instead of requiring users to know provider-specific script names.
3. Terrain should be called out explicitly in user-facing docs as part of the landscape ingest package rather than treated as an implicit side effect.

### Deferred

1. Broader weather-provider coverage beyond the current GFS and HRRR seams.
2. More aggressive weather autodiscovery beyond the current bounded raster, GRIB, and provider adapters.
3. Broader provider/package variance beyond the current LANDFIRE bundle and LFPS assumptions.
4. Live LFPS end-to-end submit validation, which still depends on external service behavior and a user-owned email.

## Scope

Included:

- a user-facing ingest workflow guide that explicitly splits canonical and custom paths
- managed canonical wrappers for landscape and weather ingest
- managed custom wrappers for landscape and weather ingest
- a manifest-light custom landscape bundle helper for fuelmaps plus terrain rasters
- documentation updates to surface the new entrypoints

Deferred:

- new weather metadata autodiscovery logic beyond existing bounded formats
- changes to the runtime ingest contract
- new provider integrations

Excluded:

- historical calibration or model changes
- Unreal or bridge work

## Design Decisions And Rationale

- Keep the runtime ingest seam unchanged. The engine should still load only normalized runtime manifests or CSV timelines.
- Add high-level wrappers instead of replacing the existing lower-level scripts. The lower-level scripts already encode useful validation seams and should remain available.
- For custom landscape bundles, treat the categorical fuel input generically. If the user supplies a mapping CSV, use it. If they do not, attempt an identity mapping only when the raster values already look like supported Scott/Burgan fuel IDs.
- Keep terrain inside the landscape workflow. Terrain is a required part of the landscape package, not a separate runtime product.
- For weather, improve top-level usability first by unifying entrypoints before adding new autodiscovery logic.

## Implementation Details

- add a new custom landscape bundle helper under `tools/prepare_landscape_custom_bundle.py`
- add managed landscape wrappers under:
  - `scripts/prepare_landscape_canonical.ps1`
  - `scripts/prepare_landscape_custom.ps1`
- add managed weather wrappers under:
  - `scripts/prepare_weather_canonical.ps1`
  - `scripts/prepare_weather_custom.ps1`
- add a user-facing workflow guide under `docs/guides/ingest_workflows.md`
- update user-facing doc indexes and script references in:
  - `README.md`
  - `docs/README.md`
  - `docs/guides/first_time_setup.md`
  - `docs/reference/landscape_weather_ingest.md`
  - `scripts/README.md`
  - `tools/README.md`

## Testing Strategy

- run the new custom landscape wrapper against the checked-in raw-raster sample and confirm the emitted package still passes ingest smoke with the known digest
- run the new canonical landscape wrapper against a checked-in canonical fixture path and confirm the emitted package still passes ingest smoke
- run the new custom weather wrapper against a checked-in custom weather source format and confirm ingest smoke passes
- run the new canonical weather wrapper against a checked-in provider fixture path and confirm ingest smoke passes
- run `git diff --check`

## Validation Evidence

- `scripts/install_gis_deps.ps1`: `GIS_DEPS_READY rasterio=1.4.4`
- `scripts/prepare_landscape_custom.ps1 -Configuration Debug`: succeeded through `CUSTOM_LANDSCAPE_BUNDLE_READY`, `GEOTIFF_SOURCE_READY`, `LANDSCAPE_PACKAGE_READY`, and `LANDSCAPE_CUSTOM_READY`
- `scripts/ingest_smoke.ps1 -Configuration Debug -Manifest out/prepared_landscape_custom/Debug/ingest_sample/landscape/landscape.manifest`: `digest=d90591dcdc092a2c`
- `scripts/prepare_landscape_canonical.ps1 -Configuration Debug`: succeeded through `LANDSCAPE_CANONICAL_READY` on the LANDFIRE bundle fixture path
- `scripts/ingest_smoke.ps1 -Configuration Debug -Manifest out/prepared_landscape_canonical/Debug/ingest_sample/landscape/landscape.manifest`: `digest=d90591dcdc092a2c`
- `scripts/prepare_landscape_canonical.ps1 -Configuration Debug -Provider LandfireRasters -OutputDir out/prepared_landscape_canonical_landfire/Debug/ingest_sample`: succeeded through `LANDSCAPE_CANONICAL_READY`
- `scripts/prepare_weather_custom.ps1 -Configuration Debug`: succeeded through `RASTER_WEATHER_PACKAGE_READY` and `WEATHER_CUSTOM_READY`
- `scripts/ingest_smoke.ps1 -Configuration Debug -Weather out/prepared_weather_custom/Debug/ingest_sample/weather/weather.manifest`: `digest=81ab3321ce84a3af`
- `scripts/prepare_weather_canonical.ps1 -Configuration Debug`: succeeded through `WEATHER_CANONICAL_READY` on the GFS fixture path
- `scripts/ingest_smoke.ps1 -Configuration Debug -Weather out/prepared_weather_canonical/Debug/ingest_sample/weather/weather.manifest`: `digest=bc31a3138ee807f7`
- `scripts/prepare_weather_canonical.ps1 -Configuration Debug -Provider HrrrNomads -OutputDir out/prepared_weather_canonical_hrrr/Debug/ingest_sample`: succeeded through `WEATHER_CANONICAL_READY`
- `python3 -m py_compile tools/prepare_landscape_custom_bundle.py`
- `git diff --check`

## Implementation Checklist

- [x] add the focused guide and prioritized gap list
- [x] implement custom landscape bundle autodiscovery helper
- [x] implement managed landscape canonical/custom wrappers
- [x] implement managed weather canonical/custom wrappers
- [x] update the user-facing docs and module indexes
- [x] validate the new wrappers end to end
- [x] archive this plan after the slice is complete

## Documentation Updates

- document the new paired canonical/custom ingest entrypoints
- make terrain explicit as part of the landscape ingest workflow
- preserve the lower-level contract notes for advanced users
