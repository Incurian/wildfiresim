param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

  [string]$SourceManifest = "",

  [string]$OutputDir = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$executable = Join-Path $PSScriptRoot "..\out\build\vs2022\bin\$Configuration\wildfire_prepare_landscape.exe"
$resolvedExecutable = (Resolve-Path $executable).Path

$fixtureRoot = Join-Path $PSScriptRoot "..\data\fixtures\ingest_sample"
if (-not $SourceManifest) {
  $SourceManifest = Join-Path $fixtureRoot "vegetation_source.manifest"
}

$usingDefaultOutput = -not $OutputDir
if ($usingDefaultOutput) {
  $OutputDir = Join-Path $PSScriptRoot "..\out\prepared_landscape\$Configuration\ingest_sample"
}

if ($usingDefaultOutput -and (Test-Path $OutputDir)) {
  Remove-Item -Recurse -Force $OutputDir
}
if (-not (Test-Path $OutputDir)) {
  New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}

$resolvedManifest = (Resolve-Path $SourceManifest).Path
$resolvedOutput = (Resolve-Path $OutputDir).Path

& $resolvedExecutable --source-manifest $resolvedManifest --output-dir $resolvedOutput
exit $LASTEXITCODE
