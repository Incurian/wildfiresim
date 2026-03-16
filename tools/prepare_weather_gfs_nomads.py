from __future__ import annotations

import argparse
import json
import os
import shutil
import time
import urllib.parse
import urllib.request
from dataclasses import dataclass
from pathlib import Path
from typing import Dict, List, Optional


@dataclass
class WeatherGfsNomadsSourceManifest:
    manifest_path: Path
    target_grid_path: Path
    api_base_url: str
    cycle_date_utc: str
    cycle_hour_utc: int
    forecast_hours: List[int]
    leftlon: float
    rightlon: float
    toplat: float
    bottomlat: float
    wind_component_scale: float
    temp_c_scale: float
    rh_pct_scale: float
    precip_mmph_scale: float


def trim(value: str) -> str:
    return value.strip()


def parse_key_value_file(path: Path) -> Dict[str, str]:
    entries: Dict[str, str] = {}
    for line_number, raw_line in enumerate(path.read_text(encoding="utf-8").splitlines(), start=1):
        line = raw_line.strip()
        if not line or line.startswith("#"):
            continue
        if "=" not in line:
            raise RuntimeError(f"invalid manifest line {line_number}: expected key=value")
        key, value = line.split("=", 1)
        key = key.strip().lower()
        value = value.strip()
        if not key or not value:
            raise RuntimeError(f"invalid manifest line {line_number}: empty key or value")
        entries[key] = value
    return entries


def resolve_path(base_dir: Path, value: str) -> Path:
    path = Path(value)
    return path if path.is_absolute() else base_dir / path


def relative_path(from_dir: Path, target_path: Path) -> str:
    return os.path.relpath(target_path, start=from_dir)


def ensure_output_dir_ready(path: Path) -> None:
    if path.exists():
        if not path.is_dir():
            raise RuntimeError(f"output path is not a directory: {path}")
        if any(path.iterdir()):
            raise RuntimeError(f"output directory must be empty: {path}")
    else:
        path.mkdir(parents=True, exist_ok=True)


def parse_cycle_date_utc(value: str) -> str:
    normalized = trim(value)
    if len(normalized) != 8 or not normalized.isdigit():
        raise RuntimeError("cycle_date_utc must use YYYYMMDD")
    return normalized


def parse_cycle_hour_utc(value: str) -> int:
    hour = int(value)
    if hour not in {0, 6, 12, 18}:
        raise RuntimeError("cycle_hour_utc must be one of 0, 6, 12, or 18")
    return hour


def parse_forecast_hours(value: str) -> List[int]:
    forecast_hours: List[int] = []
    seen = set()
    for raw_part in value.split(","):
        part = trim(raw_part)
        if not part:
            continue
        hour = int(part)
        if hour < 0:
            raise RuntimeError("forecast_hours may not contain negative values")
        if hour in seen:
            raise RuntimeError(f"forecast_hours contains duplicate hour {hour}")
        seen.add(hour)
        forecast_hours.append(hour)
    if not forecast_hours:
        raise RuntimeError("forecast_hours must contain at least one value")
    return sorted(forecast_hours)


def load_manifest(manifest_path: Path) -> WeatherGfsNomadsSourceManifest:
    entries = parse_key_value_file(manifest_path)
    if entries.get("format", "").lower() != "wf_gfs_nomads_weather_source_v1":
        raise RuntimeError("weather GFS NOMADS source manifest format must be wf_gfs_nomads_weather_source_v1")

    base_dir = manifest_path.parent
    required = [
        "target_grid",
        "cycle_date_utc",
        "cycle_hour_utc",
        "forecast_hours",
        "leftlon",
        "rightlon",
        "toplat",
        "bottomlat",
    ]
    for key in required:
        if key not in entries:
            raise RuntimeError(f"missing required weather GFS NOMADS source manifest key: {key}")

    return WeatherGfsNomadsSourceManifest(
        manifest_path=manifest_path,
        target_grid_path=resolve_path(base_dir, entries["target_grid"]),
        api_base_url=entries.get(
            "api_base_url",
            "https://nomads.ncep.noaa.gov/cgi-bin/filter_gfs_0p25.pl",
        ),
        cycle_date_utc=parse_cycle_date_utc(entries["cycle_date_utc"]),
        cycle_hour_utc=parse_cycle_hour_utc(entries["cycle_hour_utc"]),
        forecast_hours=parse_forecast_hours(entries["forecast_hours"]),
        leftlon=float(entries["leftlon"]),
        rightlon=float(entries["rightlon"]),
        toplat=float(entries["toplat"]),
        bottomlat=float(entries["bottomlat"]),
        wind_component_scale=float(entries.get("wind_component_scale", "1.0")),
        temp_c_scale=float(entries.get("temp_c_scale", "1.0")),
        rh_pct_scale=float(entries.get("rh_pct_scale", "1.0")),
        precip_mmph_scale=float(entries.get("precip_mmph_scale", "1.0")),
    )


def output_basename(manifest: WeatherGfsNomadsSourceManifest, forecast_hour: int) -> str:
    return f"gfs_0p25_{manifest.cycle_date_utc}_{manifest.cycle_hour_utc:02d}_f{forecast_hour:03d}.grb2"


def file_query_name(manifest: WeatherGfsNomadsSourceManifest, forecast_hour: int) -> str:
    return f"gfs.t{manifest.cycle_hour_utc:02d}z.pgrb2.0p25.f{forecast_hour:03d}"


def build_download_url(manifest: WeatherGfsNomadsSourceManifest, forecast_hour: int) -> str:
    params = {
        "file": file_query_name(manifest, forecast_hour),
        "lev_10_m_above_ground": "on",
        "lev_2_m_above_ground": "on",
        "lev_surface": "on",
        "var_UGRD": "on",
        "var_VGRD": "on",
        "var_TMP": "on",
        "var_RH": "on",
        "var_PRATE": "on",
        "subregion": "",
        "leftlon": f"{manifest.leftlon:g}",
        "rightlon": f"{manifest.rightlon:g}",
        "toplat": f"{manifest.toplat:g}",
        "bottomlat": f"{manifest.bottomlat:g}",
        "dir": f"/gfs.{manifest.cycle_date_utc}/{manifest.cycle_hour_utc:02d}/atmos",
    }
    return f"{manifest.api_base_url}?{urllib.parse.urlencode(params)}"


def download_with_retries(
    url: str,
    destination: Path,
    *,
    request_retries: int,
    request_retry_delay_seconds: float,
    timeout_seconds: float,
) -> None:
    attempt = 0
    while True:
        attempt += 1
        try:
            with urllib.request.urlopen(url, timeout=timeout_seconds) as response:
                payload = response.read()
            if not payload.startswith(b"GRIB"):
                raise RuntimeError(f"download did not return a GRIB payload: {url}")
            destination.write_bytes(payload)
            return
        except Exception:
            if attempt >= request_retries:
                raise
            time.sleep(request_retry_delay_seconds)


def collect_existing_grib_paths(
    manifest: WeatherGfsNomadsSourceManifest,
    existing_grib_dir: Path,
    output_dir: Path,
) -> List[Path]:
    paths: List[Path] = []
    for forecast_hour in manifest.forecast_hours:
        source_path = (existing_grib_dir / output_basename(manifest, forecast_hour)).resolve()
        if not source_path.is_file():
            raise RuntimeError(f"existing_grib_dir is missing expected file: {source_path}")
        destination_path = (output_dir / output_basename(manifest, forecast_hour)).resolve()
        shutil.copyfile(source_path, destination_path)
        paths.append(destination_path)
    return paths


def download_grib_paths(
    manifest: WeatherGfsNomadsSourceManifest,
    output_dir: Path,
    *,
    request_retries: int,
    request_retry_delay_seconds: float,
    timeout_seconds: float,
) -> List[Path]:
    paths: List[Path] = []
    for forecast_hour in manifest.forecast_hours:
        destination = output_dir / output_basename(manifest, forecast_hour)
        download_with_retries(
            build_download_url(manifest, forecast_hour),
            destination,
            request_retries=request_retries,
            request_retry_delay_seconds=request_retry_delay_seconds,
            timeout_seconds=timeout_seconds,
        )
        paths.append(destination.resolve())
    return paths


def write_generated_grib_manifest(
    manifest: WeatherGfsNomadsSourceManifest,
    output_dir: Path,
) -> Path:
    manifest_path = output_dir / "weather_grib_source.manifest"
    with manifest_path.open("w", newline="", encoding="utf-8") as output:
        output.write("format=wf_grib_weather_source_v1\n")
        output.write(f"target_grid={relative_path(output_dir, manifest.target_grid_path.resolve())}\n")
        output.write(f"grib_glob=gfs_0p25_{manifest.cycle_date_utc}_{manifest.cycle_hour_utc:02d}_f*.grb2\n")
        if manifest.wind_component_scale != 1.0:
            output.write(f"wind_component_scale={manifest.wind_component_scale:g}\n")
        if manifest.temp_c_scale != 1.0:
            output.write(f"temp_c_scale={manifest.temp_c_scale:g}\n")
        if manifest.rh_pct_scale != 1.0:
            output.write(f"rh_pct_scale={manifest.rh_pct_scale:g}\n")
        if manifest.precip_mmph_scale != 1.0:
            output.write(f"precip_mmph_scale={manifest.precip_mmph_scale:g}\n")
    return manifest_path


def write_metadata_json(
    manifest: WeatherGfsNomadsSourceManifest,
    output_dir: Path,
    *,
    download_mode: str,
    grib_paths: List[Path],
) -> Path:
    metadata_path = output_dir / "weather_nomads_run.json"
    entries = []
    for forecast_hour, grib_path in zip(manifest.forecast_hours, grib_paths):
        entries.append(
            {
                "forecast_hour": forecast_hour,
                "path": str(grib_path),
                "url": build_download_url(manifest, forecast_hour),
            }
        )
    payload = {
        "download": {
            "mode": download_mode,
            "api_base_url": manifest.api_base_url,
            "cycle_date_utc": manifest.cycle_date_utc,
            "cycle_hour_utc": manifest.cycle_hour_utc,
            "forecast_hours": manifest.forecast_hours,
            "bounding_box": {
                "leftlon": manifest.leftlon,
                "rightlon": manifest.rightlon,
                "toplat": manifest.toplat,
                "bottomlat": manifest.bottomlat,
            },
            "files": entries,
        }
    }
    metadata_path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    return metadata_path


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-manifest", required=True)
    parser.add_argument("--output-dir", required=True)
    parser.add_argument("--existing-grib-dir", default="")
    parser.add_argument("--request-retries", type=int, default=3)
    parser.add_argument("--request-retry-delay-seconds", type=float, default=3.0)
    parser.add_argument("--timeout-seconds", type=float, default=60.0)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    manifest = load_manifest(Path(args.source_manifest).resolve())
    output_dir = Path(args.output_dir).resolve()
    ensure_output_dir_ready(output_dir)

    existing_grib_dir = trim(args.existing_grib_dir)
    if existing_grib_dir:
        grib_paths = collect_existing_grib_paths(manifest, Path(existing_grib_dir).resolve(), output_dir)
        download_mode = "fixture"
    else:
        grib_paths = download_grib_paths(
            manifest,
            output_dir,
            request_retries=args.request_retries,
            request_retry_delay_seconds=args.request_retry_delay_seconds,
            timeout_seconds=args.timeout_seconds,
        )
        download_mode = "live"

    generated_manifest = write_generated_grib_manifest(manifest, output_dir)
    metadata_path = write_metadata_json(
        manifest,
        output_dir,
        download_mode=download_mode,
        grib_paths=grib_paths,
    )

    print(
        "GFS_NOMADS_READY"
        f" source_manifest={manifest.manifest_path}"
        f" generated_manifest={generated_manifest}"
        f" metadata_path={metadata_path}"
        f" download_mode={download_mode}"
        f" files={len(grib_paths)}"
        f" cycle_date_utc={manifest.cycle_date_utc}"
        f" cycle_hour_utc={manifest.cycle_hour_utc:02d}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
