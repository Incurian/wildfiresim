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
  $SourceManifest = Join-Path $repoRoot "data\fixtures\weather_grib_sample\weather_grib_source.manifest"
}

$usingDefaultOutput = -not $OutputDir
if ($usingDefaultOutput) {
  $OutputDir = Join-Path $repoRoot "out\prepared_weather_grib\$Configuration\ingest_sample"
}

$sourceManifestResolved = (Resolve-Path $SourceManifest).Path
$gribTool = (Resolve-Path (Join-Path $repoRoot "tools\prepare_weather_grib.py")).Path
$rasterScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_weather_raster.ps1")).Path

if ($usingDefaultOutput -and (Test-Path $OutputDir)) {
  Remove-Item -Recurse -Force $OutputDir
}
if (-not (Test-Path $OutputDir)) {
  New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}
$resolvedOutput = (Resolve-Path $OutputDir).Path

$generatedDir = Join-Path $resolvedOutput "generated"
New-Item -ItemType Directory -Path $generatedDir -Force | Out-Null

& python $gribTool --source-manifest $sourceManifestResolved --output-dir $generatedDir
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$generatedManifest = Join-Path $generatedDir "weather_raster_source.manifest"
& $rasterScript -Configuration $Configuration -SourceManifest $generatedManifest -OutputDir $resolvedOutput
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

Write-Output "GRIB_WEATHER_PACKAGE_READY source_manifest=$sourceManifestResolved generated_manifest=$generatedManifest final_manifest=$(Join-Path $resolvedOutput 'weather\weather.manifest')"
