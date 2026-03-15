Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Get-WildfireVisualStudioTools {
  $vswhereCandidates = @(
    "C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe",
    "C:\Program Files\Microsoft Visual Studio\Installer\vswhere.exe"
  )

  $vswhere = $vswhereCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
  if (-not $vswhere) {
    throw "vswhere.exe was not found. Install Visual Studio 2022 or update scripts\Resolve-VisualStudioTools.ps1."
  }

  $installPath = (& $vswhere -latest -products * -property installationPath | Select-Object -First 1).Trim()
  if (-not $installPath) {
    throw "No Visual Studio installation was discovered by vswhere."
  }

  $cmake = (& $vswhere -latest -products * -find Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe | Select-Object -First 1).Trim()
  if (-not $cmake) {
    throw "The Visual Studio bundled cmake.exe was not found."
  }

  $ctest = Join-Path (Split-Path $cmake -Parent) "ctest.exe"
  if (-not (Test-Path $ctest)) {
    throw "The Visual Studio bundled ctest.exe was not found."
  }

  $msbuild = Join-Path $installPath "MSBuild\Current\Bin\MSBuild.exe"
  if (-not (Test-Path $msbuild)) {
    throw "MSBuild.exe was not found under the Visual Studio installation."
  }

  [pscustomobject]@{
    InstallationPath = $installPath
    CMake = $cmake
    CTest = $ctest
    MSBuild = $msbuild
  }
}
