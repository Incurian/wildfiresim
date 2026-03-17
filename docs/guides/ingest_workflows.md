# Ingest Workflows

## Overview

The repo now exposes ingest through two explicit workflow families:

- `canonical`: start from the normal provider-backed or provider-shaped source
- `custom`: start from user-supplied local data in a supported format

The runtime seam does not change. Both workflows still emit the same runtime landscape and weather inputs consumed by the engine.

Important boundary:

- terrain is part of the landscape package workflow
- there is no separate terrain runtime package

If you are new to the repo, do the baseline bring-up in [`first_time_setup.md`](first_time_setup.md) first. Then use the workflows below when you start working with real data.

## Landscape Canonical

Use [`scripts/prepare_landscape_canonical.ps1`](../../scripts/prepare_landscape_canonical.ps1) when your source is already aligned with the repo's canonical landscape providers.

Supported provider modes:

- `LandfireBundle`: local LANDFIRE-style directory or zip archive
- `LandfireRasters`: explicit LANDFIRE raster manifest
- `Lfps`: LFPS archive replay or live LFPS download workflow

Examples:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_canonical.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_canonical.ps1 -Configuration Debug -Provider LandfireRasters -SourceManifest <landfire-source-manifest>
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_canonical.ps1 -Configuration Debug -Provider Lfps -SourceManifest <lfps-source-manifest>
```

Use this path when you want the repo to preserve provider-specific assumptions and reuse the existing LANDFIRE or LFPS adapters.

## Landscape Custom

Use [`scripts/prepare_landscape_custom.ps1`](../../scripts/prepare_landscape_custom.ps1) when the user is bringing their own fuelmap and terrain rasters.

Supported source modes:

- `Bundle`: local directory or zip archive of rasters, with bounded filename autodiscovery
- `GeoTiff`: explicit generic raster source manifest
- `Aligned`: already-aligned Arc ASCII vegetation source manifest

Examples:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_custom.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_custom.ps1 -Configuration Debug -SourceType Bundle -BundlePath <custom-raster-bundle>
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_custom.ps1 -Configuration Debug -SourceType GeoTiff -SourceManifest <custom-geotiff-source-manifest>
powershell -ExecutionPolicy Bypass -File scripts\prepare_landscape_custom.ps1 -Configuration Debug -SourceType Aligned -SourceManifest <aligned-vegetation-source-manifest>
```

Notes:

- the bundle mode can reuse a discovered or explicit mapping CSV
- if no mapping CSV is present, the bundle mode falls back to identity mapping only when the categorical raster already contains supported Scott/Burgan fuel IDs
- terrain may be supplied as direct slope components, slope plus aspect, or elevation-only with slope derived during package prep

## Weather Canonical

Use [`scripts/prepare_weather_canonical.ps1`](../../scripts/prepare_weather_canonical.ps1) when the source is a canonical provider-backed weather feed.

Supported provider modes:

- `GfsNomads`
- `HrrrNomads`

Examples:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_canonical.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_canonical.ps1 -Configuration Debug -Provider GfsNomads -ResolveLatestCycle
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_canonical.ps1 -Configuration Debug -Provider HrrrNomads -ResolveLatestCycle -UseLiveDownload
```

Use this path when you want provider-specific cycle selection and download behavior without manually chaining the lower-level GRIB and raster-weather tools.

## Weather Custom

Use [`scripts/prepare_weather_custom.ps1`](../../scripts/prepare_weather_custom.ps1) when the user is providing local weather data.

Supported source modes:

- `Csv`: scalar weather timeline
- `Manifest`: runtime gridded weather manifest
- `GeoTiff`: explicit GeoTIFF weather source manifest
- `Raster`: generalized raster weather source manifest
- `Grib`: local GRIB weather source manifest

Examples:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_custom.ps1 -Configuration Debug -SourceType Csv -SourcePath <weather.csv>
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_custom.ps1 -Configuration Debug -SourceType Manifest -SourcePath <weather.manifest>
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_custom.ps1 -Configuration Debug -SourceType GeoTiff -SourcePath <weather-geotiff-source.manifest>
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_custom.ps1 -Configuration Debug -SourceType Raster -SourcePath <weather-raster-source-manifest>
powershell -ExecutionPolicy Bypass -File scripts\prepare_weather_custom.ps1 -Configuration Debug -SourceType Grib -SourcePath <weather-grib-source-manifest>
```

Use `Csv` or `Manifest` when the data is already normalized. Use `GeoTiff`, `Raster`, or `Grib` when the repo should handle reprojection, alignment, and package emission before runtime ingest.

## Validation Pattern

After any landscape or weather preparation step, validate the emitted output with [`scripts/ingest_smoke.ps1`](../../scripts/ingest_smoke.ps1).

Examples:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Manifest <landscape-manifest>
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug -Weather <weather-path>
```

The lower-level provider-specific and format-specific scripts still exist for advanced use. Start from the canonical/custom wrappers first, then drop down to the lower-level scripts only when you need a provider-specific option that the wrapper does not expose directly.
