param(
  [ValidateSet("Debug", "Release")]
  [string]$BridgeConfiguration = "Debug",

  [ValidateSet("Development", "DebugGame")]
  [string]$ClientConfiguration = "Development",

  [string]$Scenario = "small_smoke",

  [string]$EngineRoot = "D:\UE571"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$bridgeExe = (Resolve-Path (Join-Path $PSScriptRoot "..\out\build\vs2022\bin\$BridgeConfiguration\wildfire_bridge.exe")).Path
$uproject = (Resolve-Path (Join-Path $PSScriptRoot "..\ue_client\WildfireUEClient.uproject")).Path
$editorCmd = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
if (-not (Test-Path $editorCmd)) {
  throw "UnrealEditor-Cmd.exe was not found at $editorCmd"
}

$logDir = Join-Path $PSScriptRoot "..\out\unreal_smoke"
New-Item -ItemType Directory -Force -Path $logDir | Out-Null
$bridgeLog = Join-Path $logDir "bridge.log"
$bridgeErr = Join-Path $logDir "bridge.err.log"
$unrealLog = Join-Path $logDir "unreal.log"
Remove-Item $bridgeLog,$bridgeErr,$unrealLog -Force -ErrorAction SilentlyContinue

$bridgeProcess = Start-Process -FilePath $bridgeExe -ArgumentList @("--scenario", $Scenario, "--sim-rate", "30", "--run-for-ms", "90000", "--port", "0") -RedirectStandardOutput $bridgeLog -RedirectStandardError $bridgeErr -PassThru
$unrealProcess = $null

try {
  $port = $null
  for ($i = 0; $i -lt 60; ++$i) {
    Start-Sleep -Milliseconds 200
    if (Test-Path $bridgeLog) {
      $content = Get-Content $bridgeLog -Raw
      if ($content -match 'BRIDGE_READY port=(\d+)') {
        $port = [int]$Matches[1]
        break
      }
    }
    if ($bridgeProcess.HasExited) {
      break
    }
  }

  if (-not $port) {
    throw "Bridge did not report BRIDGE_READY with a port"
  }

  $unrealArgs = @(
    $uproject,
    "-game",
    "-nullrhi",
    "-unattended",
    "-nop4",
    "-nosplash",
    "-forcelogflush",
    "-WfSmoke",
    "-WfHost=127.0.0.1",
    "-WfPort=$port",
    "-WfResponseTimeoutMs=5000",
    "-abslog=$unrealLog"
  )
  $unrealProcess = Start-Process -FilePath $editorCmd -ArgumentList $unrealArgs -PassThru
  if (-not $unrealProcess.WaitForExit(120000)) {
    throw "UnrealEditor-Cmd did not exit within the expected smoke window"
  }
  if ($unrealProcess.ExitCode -ne 0) {
    throw "UnrealEditor-Cmd exited with code $($unrealProcess.ExitCode)"
  }

  $bridgeText = if (Test-Path $bridgeLog) { Get-Content $bridgeLog -Raw } else { "" }
  $unrealText = if (Test-Path $unrealLog) { Get-Content $unrealLog -Raw } else { "" }

  if ($bridgeText -notmatch 'BRIDGE_SESSION_ACCEPTED') {
    throw "Bridge log is missing BRIDGE_SESSION_ACCEPTED"
  }
  if ($bridgeText -notmatch 'BRIDGE_COMMAND_ACCEPTED') {
    throw "Bridge log is missing BRIDGE_COMMAND_ACCEPTED"
  }
  if ($unrealText -notmatch 'Wildfire connected') {
    throw "Unreal log is missing Wildfire connected"
  }
  if ($unrealText -notmatch 'Wildfire render update') {
    throw "Unreal log is missing Wildfire render update"
  }
  if ($unrealText -notmatch 'Wildfire command ack') {
    throw "Unreal log is missing Wildfire command ack"
  }
  if ($unrealText -notmatch 'Wildfire smoke success') {
    throw "Unreal log is missing Wildfire smoke success"
  }

  Get-Content $bridgeLog
  if (Test-Path $bridgeErr) { Get-Content $bridgeErr }
  Get-Content $unrealLog
  exit 0
} finally {
  if ($null -ne $unrealProcess -and -not $unrealProcess.HasExited) {
    Stop-Process -Id $unrealProcess.Id
  }
  if (-not $bridgeProcess.HasExited) {
    Stop-Process -Id $bridgeProcess.Id -Force
  }
}
