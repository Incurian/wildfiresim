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
  $SourceManifest = Join-Path $repoRoot "data\fixtures\landfire_sample\landfire_source.manifest"
}

$usingDefaultOutput = -not $OutputDir
if ($usingDefaultOutput) {
  $OutputDir = Join-Path $repoRoot "out\prepared_landscape_landfire\$Configuration\ingest_sample"
}

$sourceManifestResolved = (Resolve-Path $SourceManifest).Path
$landfireTool = (Resolve-Path (Join-Path $repoRoot "tools\prepare_landscape_landfire.py")).Path
$geotiffTool = (Resolve-Path (Join-Path $repoRoot "tools\prepare_landscape_geotiff.py")).Path
$builderExecutable = (Resolve-Path (Join-Path $repoRoot "out\build\vs2022\bin\$Configuration\wildfire_prepare_landscape.exe")).Path

if ($usingDefaultOutput -and (Test-Path $OutputDir)) {
  Remove-Item -Recurse -Force $OutputDir
}
if (-not (Test-Path $OutputDir)) {
  New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}
$resolvedOutput = (Resolve-Path $OutputDir).Path

$generatedDir = Join-Path $resolvedOutput "generated"
$alignedDir = Join-Path $resolvedOutput "aligned"
$landscapeDir = Join-Path $resolvedOutput "landscape"
New-Item -ItemType Directory -Path $generatedDir -Force | Out-Null
New-Item -ItemType Directory -Path $alignedDir -Force | Out-Null
New-Item -ItemType Directory -Path $landscapeDir -Force | Out-Null

& python $landfireTool --source-manifest $sourceManifestResolved --output-dir $generatedDir
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$generatedManifest = Join-Path $generatedDir "geotiff_source.manifest"
& python $geotiffTool --source-manifest $generatedManifest --output-dir $alignedDir
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$alignedManifest = Join-Path $alignedDir "vegetation_source.manifest"
& $builderExecutable --source-manifest $alignedManifest --output-dir $landscapeDir
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

Write-Output "LANDFIRE_LANDSCAPE_READY source_manifest=$sourceManifestResolved generated_manifest=$generatedManifest aligned_manifest=$alignedManifest final_manifest=$(Join-Path $landscapeDir 'landscape.manifest')"
