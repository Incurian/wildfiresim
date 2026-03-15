param(
  [string]$Preset = "vs2022"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. "$PSScriptRoot\Resolve-VisualStudioTools.ps1"

$tools = Get-WildfireVisualStudioTools
& $tools.CMake --preset $Preset
exit $LASTEXITCODE
