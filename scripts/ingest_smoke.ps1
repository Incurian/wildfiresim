param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

  [string]$Manifest = "",

  [string]$Weather = "",

  [double]$AdvanceToS = 120.0
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$executable = Join-Path $PSScriptRoot "..\out\build\vs2022\bin\$Configuration\wildfire_ingest_smoke.exe"
$resolvedExecutable = (Resolve-Path $executable).Path

$fixtureRoot = Join-Path $PSScriptRoot "..\data\fixtures\ingest_sample"
if (-not $Manifest) {
  $Manifest = Join-Path $fixtureRoot "landscape_direct.manifest"
}
if (-not $Weather) {
  $Weather = Join-Path $fixtureRoot "weather.csv"
}

$resolvedManifest = (Resolve-Path $Manifest).Path
$resolvedWeather = (Resolve-Path $Weather).Path
$advanceToValue = $AdvanceToS.ToString([System.Globalization.CultureInfo]::InvariantCulture)

& $resolvedExecutable --manifest $resolvedManifest --weather $resolvedWeather --advance-to $advanceToValue
exit $LASTEXITCODE
