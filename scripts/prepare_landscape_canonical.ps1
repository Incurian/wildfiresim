param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

  [ValidateSet("LandfireBundle", "LandfireRasters", "Lfps")]
  [string]$Provider = "LandfireBundle",

  [string]$BundlePath = "",

  [string]$SourceManifest = "",

  [string]$DownloadArchive = "",

  [string]$OutputDir = "",

  [double]$TimeoutSeconds = 900,

  [double]$PollIntervalSeconds = 10,

  [int]$RequestRetries = 3,

  [double]$RetryDelaySeconds = 3,

  [switch]$SkipHealthCheck,

  [string]$ResumeJobId = "",

  [switch]$ReuseExistingArchive
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$landfireBundleScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_landscape_landfire_bundle.ps1")).Path
$landfireScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_landscape_landfire.ps1")).Path
$lfpsScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_landscape_landfire_lfps.ps1")).Path

if (-not $OutputDir) {
  $OutputDir = Join-Path $repoRoot "out\prepared_landscape_canonical\$Configuration\ingest_sample"
}
if (Test-Path $OutputDir) {
  Remove-Item -Recurse -Force $OutputDir
}
New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
$resolvedOutput = (Resolve-Path $OutputDir).Path

$sourceDescriptor = ""

switch ($Provider) {
  "LandfireBundle" {
    if (-not $BundlePath) {
      $BundlePath = Join-Path $repoRoot "data\fixtures\landfire_bundle_sample\landfire_bundle.zip"
    }
    $bundlePathResolved = (Resolve-Path $BundlePath).Path
    & $landfireBundleScript -Configuration $Configuration -BundlePath $bundlePathResolved -OutputDir $resolvedOutput
    if ($LASTEXITCODE -ne 0) {
      exit $LASTEXITCODE
    }
    $sourceDescriptor = $bundlePathResolved
  }

  "LandfireRasters" {
    if (-not $SourceManifest) {
      $SourceManifest = Join-Path $repoRoot "data\fixtures\landfire_sample\landfire_source.manifest"
    }
    $sourceManifestResolved = (Resolve-Path $SourceManifest).Path
    & $landfireScript -Configuration $Configuration -SourceManifest $sourceManifestResolved -OutputDir $resolvedOutput
    if ($LASTEXITCODE -ne 0) {
      exit $LASTEXITCODE
    }
    $sourceDescriptor = $sourceManifestResolved
  }

  "Lfps" {
    $toolArgs = @{
      Configuration = $Configuration
      OutputDir = $resolvedOutput
      TimeoutSeconds = $TimeoutSeconds
      PollIntervalSeconds = $PollIntervalSeconds
      RequestRetries = $RequestRetries
      RetryDelaySeconds = $RetryDelaySeconds
    }
    if ($SourceManifest) {
      $toolArgs.SourceManifest = (Resolve-Path $SourceManifest).Path
    }
    if ($DownloadArchive) {
      $toolArgs.DownloadArchive = (Resolve-Path $DownloadArchive).Path
    }
    if ($SkipHealthCheck) {
      $toolArgs.SkipHealthCheck = $true
    }
    if ($ResumeJobId) {
      $toolArgs.ResumeJobId = $ResumeJobId
    }
    if ($ReuseExistingArchive) {
      $toolArgs.ReuseExistingArchive = $true
    }
    & $lfpsScript @toolArgs
    if ($LASTEXITCODE -ne 0) {
      exit $LASTEXITCODE
    }
    $sourceDescriptor = if ($SourceManifest) { (Resolve-Path $SourceManifest).Path } else { "default_lfps_source" }
  }
}

$finalManifest = Join-Path $resolvedOutput "landscape\landscape.manifest"
Write-Output "LANDSCAPE_CANONICAL_READY provider=$Provider source=$sourceDescriptor final_manifest=$finalManifest"
