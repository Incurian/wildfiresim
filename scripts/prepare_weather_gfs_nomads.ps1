param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

  [string]$SourceManifest = "",

  [string]$ExistingGribDir = "",

  [string]$OutputDir = "",

  [int]$RequestRetries = 3,

  [double]$RequestRetryDelaySeconds = 3,

  [double]$TimeoutSeconds = 60,

  [switch]$UseLiveDownload
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$usingDefaultSourceManifest = -not $SourceManifest
if ($usingDefaultSourceManifest) {
  $SourceManifest = Join-Path $repoRoot "data\fixtures\weather_gfs_nomads_sample\weather_gfs_nomads_source.manifest"
}

if (-not $UseLiveDownload -and -not $ExistingGribDir -and $usingDefaultSourceManifest) {
  $ExistingGribDir = Join-Path $repoRoot "data\fixtures\weather_grib_sample"
}

$usingDefaultOutput = -not $OutputDir
if ($usingDefaultOutput) {
  $OutputDir = Join-Path $repoRoot "out\prepared_weather_gfs_nomads\$Configuration\ingest_sample"
}

$sourceManifestResolved = (Resolve-Path $SourceManifest).Path
$nomadsTool = (Resolve-Path (Join-Path $repoRoot "tools\prepare_weather_gfs_nomads.py")).Path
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

$nomadsDir = Join-Path $resolvedOutput "nomads"
New-Item -ItemType Directory -Path $nomadsDir -Force | Out-Null

$toolArgs = @(
  "--source-manifest", $sourceManifestResolved,
  "--output-dir", $nomadsDir,
  "--request-retries", "$RequestRetries",
  "--request-retry-delay-seconds", "$RequestRetryDelaySeconds",
  "--timeout-seconds", "$TimeoutSeconds"
)
if ($existingGribDirResolved) {
  $toolArgs += @("--existing-grib-dir", $existingGribDirResolved)
}

& python $nomadsTool @toolArgs
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$generatedManifest = Join-Path $nomadsDir "weather_grib_source.manifest"
& $gribScript -Configuration $Configuration -SourceManifest $generatedManifest -OutputDir $resolvedOutput
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$metadataPath = Join-Path $nomadsDir "weather_nomads_run.json"
$downloadMode = if ($existingGribDirResolved) { "fixture" } else { "live" }
if (Test-Path $metadataPath) {
  try {
    $metadata = Get-Content -Raw $metadataPath | ConvertFrom-Json
    if ($metadata.download.mode) {
      $downloadMode = $metadata.download.mode
    }
  } catch {
  }
}

Write-Output "GFS_NOMADS_WEATHER_PACKAGE_READY source_manifest=$sourceManifestResolved generated_manifest=$generatedManifest metadata_path=$metadataPath final_manifest=$(Join-Path $resolvedOutput 'weather\weather.manifest') download_mode=$downloadMode"
