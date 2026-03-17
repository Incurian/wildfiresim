param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

  [ValidateSet("GfsNomads", "HrrrNomads")]
  [string]$Provider = "GfsNomads",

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
$gfsScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_weather_gfs_nomads.ps1")).Path
$hrrrScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_weather_hrrr_nomads.ps1")).Path

if (-not $OutputDir) {
  $OutputDir = Join-Path $repoRoot "out\prepared_weather_canonical\$Configuration\ingest_sample"
}
if (Test-Path $OutputDir) {
  Remove-Item -Recurse -Force $OutputDir
}
New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
$resolvedOutput = (Resolve-Path $OutputDir).Path

$scriptPath = if ($Provider -eq "GfsNomads") { $gfsScript } else { $hrrrScript }
$toolArgs = @{
  Configuration = $Configuration
  OutputDir = $resolvedOutput
  RequestRetries = $RequestRetries
  RequestRetryDelaySeconds = $RequestRetryDelaySeconds
  TimeoutSeconds = $TimeoutSeconds
}
if ($SourceManifest) {
  $toolArgs.SourceManifest = (Resolve-Path $SourceManifest).Path
}
if ($ExistingGribDir) {
  $toolArgs.ExistingGribDir = (Resolve-Path $ExistingGribDir).Path
}
if ($CycleListingRoot) {
  if ($CycleListingRoot -match '^[a-zA-Z]+://') {
    $toolArgs.CycleListingRoot = $CycleListingRoot
  } else {
    $toolArgs.CycleListingRoot = (Resolve-Path $CycleListingRoot).Path
  }
}
if ($ResolveLatestCycle) {
  $toolArgs.ResolveLatestCycle = $true
}
if ($UseLiveDownload) {
  $toolArgs.UseLiveDownload = $true
}

& $scriptPath @toolArgs
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$sourceDescriptor = if ($SourceManifest) { (Resolve-Path $SourceManifest).Path } else { "default_$Provider" }
$finalWeatherPath = Join-Path $resolvedOutput "weather\weather.manifest"
Write-Output "WEATHER_CANONICAL_READY provider=$Provider source=$sourceDescriptor weather_path=$finalWeatherPath"
