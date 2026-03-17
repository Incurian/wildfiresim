# Managed Script Module

`scripts/` is the supported command surface for day-to-day repo use.

If this is your first time on the repo or a fresh machine, start with [`../docs/guides/first_time_setup.md`](../docs/guides/first_time_setup.md) before using this shorter script index.

Use these scripts first for:

- configure, build, and test
- ingest and protocol smoke validation
- benchmark runs
- offline landscape and weather preparation
- Unreal editor build and smoke workflows

Common entrypoints:

- [`configure.ps1`](configure.ps1)
- [`build.ps1`](build.ps1)
- [`test.ps1`](test.ps1)
- [`ingest_smoke.ps1`](ingest_smoke.ps1)
- [`protocol_smoke.ps1`](protocol_smoke.ps1)
- [`benchmark.ps1`](benchmark.ps1)
- [`build_unreal_client.ps1`](build_unreal_client.ps1)
- [`smoke_unreal_client.ps1`](smoke_unreal_client.ps1)

Optional data-prep entrypoints:

- landscape wrappers: [`prepare_landscape_canonical.ps1`](prepare_landscape_canonical.ps1), [`prepare_landscape_custom.ps1`](prepare_landscape_custom.ps1)
- landscape lower-level scripts: [`prepare_landscape.ps1`](prepare_landscape.ps1), [`prepare_landscape_geotiff.ps1`](prepare_landscape_geotiff.ps1), [`prepare_landscape_landfire.ps1`](prepare_landscape_landfire.ps1), [`prepare_landscape_landfire_bundle.ps1`](prepare_landscape_landfire_bundle.ps1), [`prepare_landscape_landfire_lfps.ps1`](prepare_landscape_landfire_lfps.ps1)
- weather wrappers: [`prepare_weather_canonical.ps1`](prepare_weather_canonical.ps1), [`prepare_weather_custom.ps1`](prepare_weather_custom.ps1)
- weather lower-level scripts: [`prepare_weather_geotiff.ps1`](prepare_weather_geotiff.ps1), [`prepare_weather_raster.ps1`](prepare_weather_raster.ps1), [`prepare_weather_grib.ps1`](prepare_weather_grib.ps1), [`prepare_weather_gfs_nomads.ps1`](prepare_weather_gfs_nomads.ps1), [`prepare_weather_hrrr_nomads.ps1`](prepare_weather_hrrr_nomads.ps1)

From WSL, the validated pattern is still to invoke these through Windows PowerShell so Visual Studio tool discovery stays aligned:

```bash
WIN_PWSH="<path-to-windows-pwsh-exe>"
"$WIN_PWSH" -NoLogo -NoProfile -ExecutionPolicy Bypass -File scripts/build.ps1 -Configuration Debug
```

Set `WIN_PWSH` to your Windows PowerShell 7 executable, or to `pwsh.exe` if that command is already available on your WSL `PATH`.

For script conventions and maintenance rules, see [`README.dev.md`](README.dev.md).
