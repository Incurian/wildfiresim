param(
  [switch]$ForceReinstall
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$requirementsPath = Resolve-Path (Join-Path $PSScriptRoot "..\requirements-gis.txt")
# Pin pip/rasterio temp files to a repo-local directory to avoid Windows temp-path and permission issues.
$tmpRoot = Join-Path (Resolve-Path (Join-Path $PSScriptRoot "..")) "out\tmp\pip"
New-Item -ItemType Directory -Force -Path $tmpRoot | Out-Null
$env:TMP = $tmpRoot
$env:TEMP = $tmpRoot

if (-not $ForceReinstall) {
  try {
    $version = (& python -c "import rasterio; print(rasterio.__version__)").Trim()
    if ($version) {
      Write-Output "GIS_DEPS_READY rasterio=$version"
      exit 0
    }
  } catch {
  }
}

& python -m pip install --upgrade --disable-pip-version-check -r $requirementsPath
if ($LASTEXITCODE -ne 0) {
  exit $LASTEXITCODE
}

$version = (& python -c "import rasterio; print(rasterio.__version__)").Trim()
Write-Output "GIS_DEPS_READY rasterio=$version"
