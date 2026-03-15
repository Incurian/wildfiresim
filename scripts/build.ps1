param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. "$PSScriptRoot\Resolve-VisualStudioTools.ps1"

$tools = Get-WildfireVisualStudioTools
$preset = if ($Configuration -eq "Debug") { "vs2022-debug" } else { "vs2022-release" }
& $tools.CMake --build --preset $preset
exit $LASTEXITCODE
