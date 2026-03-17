param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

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
$usingDefaultSourceManifest = -not $SourceManifest
if ($usingDefaultSourceManifest) {
  $SourceManifest = Join-Path $repoRoot "data\fixtures\landfire_lfps_sample\landfire_lfps_source.manifest"
}
if (-not $DownloadArchive -and $usingDefaultSourceManifest) {
  $DownloadArchive = Join-Path $repoRoot "data\fixtures\landfire_lfps_sample\landfire_lfps_download.zip"
}

$usingDefaultOutput = -not $OutputDir
if ($usingDefaultOutput) {
  $OutputDir = Join-Path $repoRoot "out\prepared_landscape_landfire_lfps\$Configuration\ingest_sample"
}

$sourceManifestResolved = (Resolve-Path $SourceManifest).Path
$downloadArchiveResolved = ""
if ($DownloadArchive) {
  $downloadArchiveResolved = (Resolve-Path $DownloadArchive).Path
}
$lfpsTool = (Resolve-Path (Join-Path $repoRoot "tools\prepare_landscape_landfire_lfps.py")).Path
$landfireScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_landscape_landfire.ps1")).Path

if ($usingDefaultOutput -and -not $ResumeJobId -and -not $ReuseExistingArchive -and (Test-Path $OutputDir)) {
  Remove-Item -Recurse -Force $OutputDir
}
if (-not (Test-Path $OutputDir)) {
  New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}
$resolvedOutput = (Resolve-Path $OutputDir).Path

if ($ReuseExistingArchive) {
  # Reusing the archive keeps the LFPS download cache and run metadata, but regenerates downstream outputs.
  foreach ($downstreamDirName in @("generated", "aligned", "landscape")) {
    $downstreamDir = Join-Path $resolvedOutput $downstreamDirName
    if (Test-Path $downstreamDir) {
      Remove-Item -Recurse -Force $downstreamDir
    }
  }
}

$lfpsDir = Join-Path $resolvedOutput "lfps"
New-Item -ItemType Directory -Path $lfpsDir -Force | Out-Null

$toolArgs = @(
  "--source-manifest", $sourceManifestResolved,
  "--output-dir", $lfpsDir,
  "--timeout-seconds", "$TimeoutSeconds",
  "--poll-interval-seconds", "$PollIntervalSeconds",
  "--request-retries", "$RequestRetries",
  "--request-retry-delay-seconds", "$RetryDelaySeconds"
)
if ($downloadArchiveResolved) {
  $toolArgs += @("--download-archive", $downloadArchiveResolved)
}
if ($SkipHealthCheck) {
  $toolArgs += "--skip-health-check"
}
if ($ResumeJobId) {
  $toolArgs += @("--resume-job-id", $ResumeJobId)
}
if ($ReuseExistingArchive) {
  $toolArgs += "--reuse-existing-archive"
}

& python $lfpsTool @toolArgs
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$generatedManifest = Join-Path $lfpsDir "landfire_source.manifest"
& $landfireScript -Configuration $Configuration -SourceManifest $generatedManifest -OutputDir $resolvedOutput
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$metadataPath = Join-Path $lfpsDir "lfps_run.json"
$downloadMode = if ($downloadArchiveResolved) { "archive" } else { "live" }
if (Test-Path $metadataPath) {
  try {
    $metadata = Get-Content -Raw $metadataPath | ConvertFrom-Json
    if ($metadata.download.mode) {
      $downloadMode = $metadata.download.mode
    }
  } catch {
  }
}
Write-Output "LANDFIRE_LFPS_LANDSCAPE_READY source_manifest=$sourceManifestResolved generated_manifest=$generatedManifest metadata_path=$metadataPath final_manifest=$(Join-Path $resolvedOutput 'landscape\landscape.manifest') download_mode=$downloadMode"
