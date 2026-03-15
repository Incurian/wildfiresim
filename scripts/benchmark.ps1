param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

  [string]$Scenario = "",

  [int]$Repeat = 1,

  [switch]$Phases,

  [switch]$List
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$executable = Join-Path $PSScriptRoot "..\out\build\vs2022\bin\$Configuration\wildfire_benchmark.exe"
$resolvedExecutable = (Resolve-Path $executable).Path

$arguments = @()
if ($List) {
  $arguments += "--list"
}
if ($Scenario) {
  $arguments += @("--scenario", $Scenario)
}
if ($Repeat -gt 1) {
  $arguments += @("--repeat", $Repeat)
}
if ($Phases) {
  $arguments += "--phases"
}

& $resolvedExecutable @arguments
exit $LASTEXITCODE
