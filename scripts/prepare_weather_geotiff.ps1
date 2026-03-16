param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

  [string]$SourceManifest = "",

  [string]$OutputDir = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
if (-not $SourceManifest) {
  $SourceManifest = Join-Path $repoRoot "data\fixtures\weather_geotiff_sample\weather_geotiff_source.manifest"
}

$usingDefaultOutput = -not $OutputDir
if ($usingDefaultOutput) {
  $OutputDir = Join-Path $repoRoot "out\prepared_weather_geotiff\$Configuration\ingest_sample"
}

$sourceManifestResolved = (Resolve-Path $SourceManifest).Path
$pythonTool = (Resolve-Path (Join-Path $repoRoot "tools\prepare_weather_geotiff.py")).Path

if ($usingDefaultOutput -and (Test-Path $OutputDir)) {
  Remove-Item -Recurse -Force $OutputDir
}
if (-not (Test-Path $OutputDir)) {
  New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}
$resolvedOutput = (Resolve-Path $OutputDir).Path

$weatherDir = Join-Path $resolvedOutput "weather"
New-Item -ItemType Directory -Path $weatherDir -Force | Out-Null

& python $pythonTool --source-manifest $sourceManifestResolved --output-dir $weatherDir
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

Write-Output "GEOTIFF_WEATHER_PACKAGE_READY source_manifest=$sourceManifestResolved final_manifest=$(Join-Path $weatherDir 'weather.manifest')"
