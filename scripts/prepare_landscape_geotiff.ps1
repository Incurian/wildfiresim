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
  $SourceManifest = Join-Path $repoRoot "data\fixtures\geotiff_sample\geotiff_source.manifest"
}

$usingDefaultOutput = -not $OutputDir
if ($usingDefaultOutput) {
  $OutputDir = Join-Path $repoRoot "out\prepared_landscape_geotiff\$Configuration\ingest_sample"
}

$sourceManifestResolved = (Resolve-Path $SourceManifest).Path
$pythonTool = (Resolve-Path (Join-Path $repoRoot "tools\prepare_landscape_geotiff.py")).Path
$builderExecutable = (Resolve-Path (Join-Path $repoRoot "out\build\vs2022\bin\$Configuration\wildfire_prepare_landscape.exe")).Path

if ($usingDefaultOutput -and (Test-Path $OutputDir)) {
  Remove-Item -Recurse -Force $OutputDir
}
if (-not (Test-Path $OutputDir)) {
  New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}
$resolvedOutput = (Resolve-Path $OutputDir).Path

$alignedDir = Join-Path $resolvedOutput "aligned"
$landscapeDir = Join-Path $resolvedOutput "landscape"
New-Item -ItemType Directory -Path $alignedDir -Force | Out-Null
New-Item -ItemType Directory -Path $landscapeDir -Force | Out-Null

& python $pythonTool --source-manifest $sourceManifestResolved --output-dir $alignedDir
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$alignedManifest = Join-Path $alignedDir "vegetation_source.manifest"
& $builderExecutable --source-manifest $alignedManifest --output-dir $landscapeDir
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

Write-Output "GEOTIFF_LANDSCAPE_READY source_manifest=$sourceManifestResolved aligned_manifest=$alignedManifest final_manifest=$(Join-Path $landscapeDir 'landscape.manifest')"
