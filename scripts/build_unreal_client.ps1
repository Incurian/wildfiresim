param(
  [ValidateSet("Development", "DebugGame")]
  [string]$ClientConfiguration = "Development",

  [switch]$IncludeGameTarget,

  [string]$EngineRoot = "D:\UE571"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$buildBat = Join-Path $EngineRoot "Engine\Build\BatchFiles\Build.bat"
$uproject = (Resolve-Path (Join-Path $PSScriptRoot "..\ue_client\WildfireUEClient.uproject")).Path
if (-not (Test-Path $buildBat)) {
  throw "Build.bat was not found at $buildBat"
}

& $buildBat WildfireUEClientEditor Win64 $ClientConfiguration $uproject -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) {
  throw "WildfireUEClientEditor build failed with exit code $LASTEXITCODE"
}

if ($IncludeGameTarget) {
  & $buildBat WildfireUEClient Win64 $ClientConfiguration $uproject -WaitMutex -NoHotReloadFromIDE
  if ($LASTEXITCODE -ne 0) {
    throw "WildfireUEClient build failed with exit code $LASTEXITCODE"
  }
}

