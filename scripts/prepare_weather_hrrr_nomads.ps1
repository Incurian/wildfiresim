param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

  [string]$SourceManifest = "",

  [string]$ExistingGribDir = "",

  [string]$CycleListingRoot = "",

  [string]$OutputDir = "",

  [int]$RequestRetries = 3,

  [double]$RequestRetryDelaySeconds = 3,

  [double]$TimeoutSeconds = 60,

  [switch]$ResolveLatestCycle,

  [switch]$UseLiveDownload
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$usingDefaultSourceManifest = -not $SourceManifest
if ($usingDefaultSourceManifest) {
  $defaultManifestName = if ($ResolveLatestCycle) {
    "weather_hrrr_nomads_latest_source.manifest"
  } else {
    "weather_hrrr_nomads_source.manifest"
  }
  $SourceManifest = Join-Path $repoRoot "data\fixtures\weather_hrrr_nomads_sample\$defaultManifestName"
}

# Keep the default path offline and reproducible for smoke coverage; pass -UseLiveDownload to hit live NOMADS endpoints.
if (-not $UseLiveDownload -and -not $ExistingGribDir -and $usingDefaultSourceManifest) {
  $ExistingGribDir = Join-Path $repoRoot "data\fixtures\weather_hrrr_nomads_sample"
}

if (-not $UseLiveDownload -and -not $CycleListingRoot -and $ResolveLatestCycle -and $usingDefaultSourceManifest) {
  $CycleListingRoot = Join-Path $repoRoot "data\fixtures\weather_hrrr_nomads_sample\listings"
}

$usingDefaultOutput = -not $OutputDir
if ($usingDefaultOutput) {
  $OutputDir = Join-Path $repoRoot "out\prepared_weather_hrrr_nomads\$Configuration\ingest_sample"
}

$sourceManifestResolved = (Resolve-Path $SourceManifest).Path
$hrrrTool = (Resolve-Path (Join-Path $repoRoot "tools\prepare_weather_hrrr_nomads.py")).Path
$gribScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_weather_grib.ps1")).Path

$existingGribDirResolved = ""
if ($ExistingGribDir) {
  $existingGribDirResolved = (Resolve-Path $ExistingGribDir).Path
}

if ($usingDefaultOutput -and (Test-Path $OutputDir)) {
  Remove-Item -Recurse -Force $OutputDir
}
if (-not (Test-Path $OutputDir)) {
  New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}
$resolvedOutput = (Resolve-Path $OutputDir).Path

$hrrrDir = Join-Path $resolvedOutput "hrrr"
New-Item -ItemType Directory -Path $hrrrDir -Force | Out-Null

$toolArgs = @(
  "--source-manifest", $sourceManifestResolved,
  "--output-dir", $hrrrDir,
  "--request-retries", "$RequestRetries",
  "--request-retry-delay-seconds", "$RequestRetryDelaySeconds",
  "--timeout-seconds", "$TimeoutSeconds"
)
if ($existingGribDirResolved) {
  $toolArgs += @("--existing-grib-dir", $existingGribDirResolved)
}
if ($CycleListingRoot) {
  if ($CycleListingRoot -match '^[a-zA-Z]+://') {
    $cycleListingRootResolved = $CycleListingRoot
  } else {
    $cycleListingRootResolved = (Resolve-Path $CycleListingRoot).Path
  }
  $toolArgs += @("--cycle-listing-root", $cycleListingRootResolved)
}

& python $hrrrTool @toolArgs
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$generatedManifest = Join-Path $hrrrDir "weather_grib_source.manifest"
& $gribScript -Configuration $Configuration -SourceManifest $generatedManifest -OutputDir $resolvedOutput
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$metadataPath = Join-Path $hrrrDir "weather_hrrr_run.json"
$downloadMode = if ($existingGribDirResolved) { "fixture" } else { "live" }
$resolvedCycleDate = ""
$resolvedCycleHour = ""
$cycleSelector = if ($ResolveLatestCycle) { "latest_available" } else { "explicit" }
if (Test-Path $metadataPath) {
  try {
    $metadata = Get-Content -Raw $metadataPath | ConvertFrom-Json
    if ($metadata.download.mode) {
      $downloadMode = $metadata.download.mode
    }
    if ($metadata.cycle.selector) {
      $cycleSelector = $metadata.cycle.selector
    }
    if ($metadata.cycle.resolved_date_utc) {
      $resolvedCycleDate = $metadata.cycle.resolved_date_utc
    }
    if ($metadata.cycle.resolved_hour_utc -ne $null) {
      $resolvedCycleHour = "{0:D2}" -f [int]$metadata.cycle.resolved_hour_utc
    }
  } catch {
  }
}

Write-Output "HRRR_NOMADS_WEATHER_PACKAGE_READY source_manifest=$sourceManifestResolved generated_manifest=$generatedManifest metadata_path=$metadataPath final_manifest=$(Join-Path $resolvedOutput 'weather\weather.manifest') download_mode=$downloadMode cycle_selector=$cycleSelector cycle_date_utc=$resolvedCycleDate cycle_hour_utc=$resolvedCycleHour domain=conus"
