param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

  [string]$BundlePath = "",

  [string]$OutputDir = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
if (-not $BundlePath) {
  $BundlePath = Join-Path $repoRoot "data\fixtures\landfire_bundle_sample\landfire_bundle.zip"
}

$usingDefaultOutput = -not $OutputDir
if ($usingDefaultOutput) {
  $OutputDir = Join-Path $repoRoot "out\prepared_landscape_landfire_bundle\$Configuration\ingest_sample"
}

$bundlePathResolved = (Resolve-Path $BundlePath).Path
$bundleTool = (Resolve-Path (Join-Path $repoRoot "tools\prepare_landscape_landfire_bundle.py")).Path
$landfireScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_landscape_landfire.ps1")).Path

if ($usingDefaultOutput -and (Test-Path $OutputDir)) {
  Remove-Item -Recurse -Force $OutputDir
}
if (-not (Test-Path $OutputDir)) {
  New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}
$resolvedOutput = (Resolve-Path $OutputDir).Path

$autodiscoveredDir = Join-Path $resolvedOutput "autodiscovered"
New-Item -ItemType Directory -Path $autodiscoveredDir -Force | Out-Null

& python $bundleTool --bundle-path $bundlePathResolved --output-dir $autodiscoveredDir
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$autodiscoveredManifest = Join-Path $autodiscoveredDir "landfire_source.manifest"
& $landfireScript -Configuration $Configuration -SourceManifest $autodiscoveredManifest -OutputDir $resolvedOutput
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

Write-Output "LANDFIRE_BUNDLE_LANDSCAPE_READY bundle_path=$bundlePathResolved autodiscovered_manifest=$autodiscoveredManifest final_manifest=$(Join-Path $resolvedOutput 'landscape\landscape.manifest')"
