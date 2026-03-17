param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

  [ValidateSet("Csv", "Manifest", "GeoTiff", "Raster", "Grib")]
  [string]$SourceType = "Raster",

  [string]$SourcePath = "",

  [string]$OutputDir = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$weatherGeoTiffScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_weather_geotiff.ps1")).Path
$weatherRasterScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_weather_raster.ps1")).Path
$weatherGribScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_weather_grib.ps1")).Path

$finalWeatherPath = ""
$sourceDescriptor = ""

switch ($SourceType) {
  "Csv" {
    if (-not $SourcePath) {
      $SourcePath = Join-Path $repoRoot "data\fixtures\ingest_sample\weather.csv"
    }
    $finalWeatherPath = (Resolve-Path $SourcePath).Path
    $sourceDescriptor = $finalWeatherPath
  }

  "Manifest" {
    if (-not $SourcePath) {
      $SourcePath = Join-Path $repoRoot "data\fixtures\ingest_sample\weather_gridded.manifest"
    }
    $finalWeatherPath = (Resolve-Path $SourcePath).Path
    $sourceDescriptor = $finalWeatherPath
  }

  default {
    if (-not $OutputDir) {
      $OutputDir = Join-Path $repoRoot "out\prepared_weather_custom\$Configuration\ingest_sample"
    }
    if (Test-Path $OutputDir) {
      Remove-Item -Recurse -Force $OutputDir
    }
    New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
    $resolvedOutput = (Resolve-Path $OutputDir).Path

    switch ($SourceType) {
      "GeoTiff" {
        if (-not $SourcePath) {
          $SourcePath = Join-Path $repoRoot "data\fixtures\weather_geotiff_sample\weather_geotiff_source.manifest"
        }
        $sourcePathResolved = (Resolve-Path $SourcePath).Path
        & $weatherGeoTiffScript -Configuration $Configuration -SourceManifest $sourcePathResolved -OutputDir $resolvedOutput
      }

      "Raster" {
        if (-not $SourcePath) {
          $SourcePath = Join-Path $repoRoot "data\fixtures\weather_raster_sample\weather_raster_source.manifest"
        }
        $sourcePathResolved = (Resolve-Path $SourcePath).Path
        & $weatherRasterScript -Configuration $Configuration -SourceManifest $sourcePathResolved -OutputDir $resolvedOutput
      }

      "Grib" {
        if (-not $SourcePath) {
          $SourcePath = Join-Path $repoRoot "data\fixtures\weather_grib_sample\weather_grib_source.manifest"
        }
        $sourcePathResolved = (Resolve-Path $SourcePath).Path
        & $weatherGribScript -Configuration $Configuration -SourceManifest $sourcePathResolved -OutputDir $resolvedOutput
      }
    }

    if ($LASTEXITCODE -ne 0) {
      exit $LASTEXITCODE
    }

    $finalWeatherPath = Join-Path $resolvedOutput "weather\weather.manifest"
    $sourceDescriptor = $sourcePathResolved
  }
}

Write-Output "WEATHER_CUSTOM_READY source_type=$SourceType source=$sourceDescriptor weather_path=$finalWeatherPath"
