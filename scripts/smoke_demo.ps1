param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$executable = Join-Path $PSScriptRoot "..\out\build\vs2022\bin\$Configuration\wildfire_demo.exe"
$resolvedExecutable = (Resolve-Path $executable).Path

& $resolvedExecutable
exit $LASTEXITCODE
