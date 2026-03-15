param(
  [ValidateSet("Debug", "Release")]
  [string]$Configuration = "Debug",

  [string]$Scenario = "small_smoke"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$bridgeExe = (Resolve-Path (Join-Path $PSScriptRoot "..\out\build\vs2022\bin\$Configuration\wildfire_bridge.exe")).Path
$clientExe = (Resolve-Path (Join-Path $PSScriptRoot "..\out\build\vs2022\bin\$Configuration\wildfire_protocol_client.exe")).Path
$logDir = Join-Path $PSScriptRoot "..\out\protocol_smoke"
New-Item -ItemType Directory -Force -Path $logDir | Out-Null
$bridgeLog = Join-Path $logDir "bridge.log"
$bridgeErr = Join-Path $logDir "bridge.err.log"
$clientLog = Join-Path $logDir "client.log"
$clientErr = Join-Path $logDir "client.err.log"
Remove-Item $bridgeLog,$bridgeErr,$clientLog,$clientErr -Force -ErrorAction SilentlyContinue

$bridgeProcess = Start-Process -FilePath $bridgeExe -ArgumentList @("--scenario", $Scenario, "--sim-rate", "30", "--run-for-ms", "10000", "--port", "0") -RedirectStandardOutput $bridgeLog -RedirectStandardError $bridgeErr -PassThru

try {
  $port = $null
  for ($i = 0; $i -lt 50; ++$i) {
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

  $clientProcess = Start-Process -FilePath $clientExe -ArgumentList @("--host", "127.0.0.1", "--port", "$port", "--timeout-ms", "5000") -RedirectStandardOutput $clientLog -RedirectStandardError $clientErr -PassThru -Wait
  if ($clientProcess.ExitCode -ne 0) {
    throw "Protocol client exited with code $($clientProcess.ExitCode)"
  }

  $bridgeProcess.WaitForExit(12000) | Out-Null
  if (-not $bridgeProcess.HasExited) {
    throw "Bridge did not exit within the expected smoke window"
  }

  $bridgeText = if (Test-Path $bridgeLog) { Get-Content $bridgeLog -Raw } else { "" }
  $clientText = if (Test-Path $clientLog) { Get-Content $clientLog -Raw } else { "" }
  if ($clientText -notmatch 'PROTOCOL_CLIENT_SUCCESS') {
    throw "Protocol client log is missing PROTOCOL_CLIENT_SUCCESS"
  }
  if ($bridgeText -notmatch 'BRIDGE_SESSION_ACCEPTED') {
    throw "Bridge log is missing BRIDGE_SESSION_ACCEPTED"
  }
  if ($bridgeText -notmatch 'BRIDGE_STOPPED') {
    throw "Bridge log is missing BRIDGE_STOPPED"
  }

  Get-Content $bridgeLog
  if (Test-Path $bridgeErr) { Get-Content $bridgeErr }
  Get-Content $clientLog
  if (Test-Path $clientErr) { Get-Content $clientErr }
  exit 0
} finally {
  if (-not $bridgeProcess.HasExited) {
    Stop-Process -Id $bridgeProcess.Id -Force
  }
}
