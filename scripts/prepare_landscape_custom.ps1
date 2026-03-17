param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

  [ValidateSet("Bundle", "GeoTiff", "Aligned")]
  [string]$SourceType = "Bundle",

  [string]$BundlePath = "",

  [string]$SourceManifest = "",

  [string]$FuelMappingCsv = "",

  [string]$TargetGrid = "",

  [int]$FuelModelIdNoData = 99,

  [double]$CanopyCoverScale = [double]::NaN,

  [double]$CanopyBaseHeightScale = [double]::NaN,

  [double]$CanopyBulkDensityScale = [double]::NaN,

  [double]$SlopeComponentScale = [double]::NaN,

  [string]$OutputDir = ""
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$prepareLandscapeScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_landscape.ps1")).Path
$prepareGeoTiffScript = (Resolve-Path (Join-Path $repoRoot "scripts\prepare_landscape_geotiff.ps1")).Path
$customBundleTool = (Resolve-Path (Join-Path $repoRoot "tools\prepare_landscape_custom_bundle.py")).Path

if (-not $OutputDir) {
  $OutputDir = Join-Path $repoRoot "out\prepared_landscape_custom\$Configuration\ingest_sample"
}
if (Test-Path $OutputDir) {
  Remove-Item -Recurse -Force $OutputDir
}
New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
$resolvedOutput = (Resolve-Path $OutputDir).Path

$sourceDescriptor = ""

switch ($SourceType) {
  "Bundle" {
    if (-not $BundlePath) {
      $BundlePath = Join-Path $repoRoot "data\fixtures\geotiff_sample"
    }
    $bundlePathResolved = (Resolve-Path $BundlePath).Path
    $generatedDir = Join-Path $resolvedOutput "generated"
    New-Item -ItemType Directory -Path $generatedDir -Force | Out-Null

    $toolArgs = @(
      "--bundle-path", $bundlePathResolved,
      "--output-dir", $generatedDir,
      "--fuel-model-id-nodata", "$FuelModelIdNoData"
    )
    if ($FuelMappingCsv) {
      $toolArgs += @("--fuel-mapping-csv", (Resolve-Path $FuelMappingCsv).Path)
    }
    if ($TargetGrid) {
      $toolArgs += @("--target-grid", (Resolve-Path $TargetGrid).Path)
    }
    if (-not [double]::IsNaN($CanopyCoverScale)) {
      $toolArgs += @("--canopy-cover-scale", "$CanopyCoverScale")
    }
    if (-not [double]::IsNaN($CanopyBaseHeightScale)) {
      $toolArgs += @("--canopy-base-height-scale", "$CanopyBaseHeightScale")
    }
    if (-not [double]::IsNaN($CanopyBulkDensityScale)) {
      $toolArgs += @("--canopy-bulk-density-scale", "$CanopyBulkDensityScale")
    }
    if (-not [double]::IsNaN($SlopeComponentScale)) {
      $toolArgs += @("--slope-component-scale", "$SlopeComponentScale")
    }

    & python $customBundleTool @toolArgs
    if ($LASTEXITCODE -ne 0) {
      exit $LASTEXITCODE
    }

    $generatedManifest = Join-Path $generatedDir "geotiff_source.manifest"
    & $prepareGeoTiffScript -Configuration $Configuration -SourceManifest $generatedManifest -OutputDir $resolvedOutput
    if ($LASTEXITCODE -ne 0) {
      exit $LASTEXITCODE
    }

    $sourceDescriptor = $bundlePathResolved
  }

  "GeoTiff" {
    if (-not $SourceManifest) {
      $SourceManifest = Join-Path $repoRoot "data\fixtures\geotiff_sample\geotiff_source.manifest"
    }
    $sourceManifestResolved = (Resolve-Path $SourceManifest).Path
    & $prepareGeoTiffScript -Configuration $Configuration -SourceManifest $sourceManifestResolved -OutputDir $resolvedOutput
    if ($LASTEXITCODE -ne 0) {
      exit $LASTEXITCODE
    }
    $sourceDescriptor = $sourceManifestResolved
  }

  "Aligned" {
    if (-not $SourceManifest) {
      $SourceManifest = Join-Path $repoRoot "data\fixtures\ingest_sample\vegetation_source.manifest"
    }
    $sourceManifestResolved = (Resolve-Path $SourceManifest).Path
    & $prepareLandscapeScript -Configuration $Configuration -SourceManifest $sourceManifestResolved -OutputDir (Join-Path $resolvedOutput "landscape")
    if ($LASTEXITCODE -ne 0) {
      exit $LASTEXITCODE
    }
    $sourceDescriptor = $sourceManifestResolved
  }
}

$finalManifest = Join-Path $resolvedOutput "landscape\landscape.manifest"
Write-Output "LANDSCAPE_CUSTOM_READY source_type=$SourceType source=$sourceDescriptor final_manifest=$finalManifest"
