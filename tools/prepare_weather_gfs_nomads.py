from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import time
import urllib.parse
import urllib.request
from dataclasses import dataclass
from pathlib import Path
from typing import Dict, List, Optional


DEFAULT_NOMADS_API_BASE_URL = "https://nomads.ncep.noaa.gov/cgi-bin/filter_gfs_0p25.pl"
DEFAULT_NOMADS_CYCLE_LISTING_ROOT = "https://nomads.ncep.noaa.gov/pub/data/nccf/com/gfs/prod/"

DATE_DIRECTORY_RE = re.compile(r"^gfs\.(\d{8})/$")
CYCLE_DIRECTORY_RE = re.compile(r"^(00|06|12|18)/$")
HREF_RE = re.compile(r'href="([^"]+)"', re.IGNORECASE)


@dataclass
class WeatherGfsNomadsSourceManifest:
    manifest_path: Path
    target_grid_path: Path
    api_base_url: str
    cycle_selector: str
    cycle_date_utc: Optional[str]
    cycle_hour_utc: Optional[int]
    cycle_listing_root: Optional[str]
    forecast_hours: List[int]
    leftlon: float
    rightlon: float
    toplat: float
    bottomlat: float
    wind_component_scale: float
    temp_c_scale: float
    rh_pct_scale: float
    precip_mmph_scale: float


@dataclass
class ResolvedCycle:
    selector: str
    cycle_date_utc: str
    cycle_hour_utc: int
    cycle_listing_root: Optional[str]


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


def is_network_location(value: str) -> bool:
    normalized = value.lower()
    return normalized.startswith("http://") or normalized.startswith("https://") or normalized.startswith("file://")


def resolve_location(base_dir: Path, value: str) -> str:
    return value if is_network_location(value) else str(resolve_path(base_dir, value).resolve())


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


def parse_cycle_selector(value: str) -> str:
    selector = trim(value).lower()
    if selector not in {"explicit", "latest_available"}:
        raise RuntimeError("cycle_selector must be explicit or latest_available")
    return selector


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


def load_manifest(manifest_path: Path, cycle_listing_root_override: str) -> WeatherGfsNomadsSourceManifest:
    entries = parse_key_value_file(manifest_path)
    if entries.get("format", "").lower() != "wf_gfs_nomads_weather_source_v1":
        raise RuntimeError("weather GFS NOMADS source manifest format must be wf_gfs_nomads_weather_source_v1")

    base_dir = manifest_path.parent
    required = [
        "target_grid",
        "forecast_hours",
        "leftlon",
        "rightlon",
        "toplat",
        "bottomlat",
    ]
    for key in required:
        if key not in entries:
            raise RuntimeError(f"missing required weather GFS NOMADS source manifest key: {key}")

    cycle_selector = parse_cycle_selector(entries.get("cycle_selector", "explicit"))
    cycle_date_utc: Optional[str] = None
    cycle_hour_utc: Optional[int] = None

    if cycle_selector == "explicit":
        if "cycle_date_utc" not in entries or "cycle_hour_utc" not in entries:
            raise RuntimeError("explicit cycle selection requires cycle_date_utc and cycle_hour_utc")
        cycle_date_utc = parse_cycle_date_utc(entries["cycle_date_utc"])
        cycle_hour_utc = parse_cycle_hour_utc(entries["cycle_hour_utc"])
    else:
        if "cycle_date_utc" in entries or "cycle_hour_utc" in entries:
            raise RuntimeError("latest_available cycle selection may not set cycle_date_utc or cycle_hour_utc")

    cycle_listing_root = trim(cycle_listing_root_override)
    if cycle_listing_root:
        resolved_cycle_listing_root = resolve_location(base_dir, cycle_listing_root)
    elif "cycle_listing_root" in entries:
        resolved_cycle_listing_root = resolve_location(base_dir, entries["cycle_listing_root"])
    elif cycle_selector == "latest_available":
        resolved_cycle_listing_root = DEFAULT_NOMADS_CYCLE_LISTING_ROOT
    else:
        resolved_cycle_listing_root = None

    return WeatherGfsNomadsSourceManifest(
        manifest_path=manifest_path,
        target_grid_path=resolve_path(base_dir, entries["target_grid"]),
        api_base_url=entries.get("api_base_url", DEFAULT_NOMADS_API_BASE_URL),
        cycle_selector=cycle_selector,
        cycle_date_utc=cycle_date_utc,
        cycle_hour_utc=cycle_hour_utc,
        cycle_listing_root=resolved_cycle_listing_root,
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


def output_basename(cycle_date_utc: str, cycle_hour_utc: int, forecast_hour: int) -> str:
    return f"gfs_0p25_{cycle_date_utc}_{cycle_hour_utc:02d}_f{forecast_hour:03d}.grb2"


def file_query_name(cycle_hour_utc: int, forecast_hour: int) -> str:
    return f"gfs.t{cycle_hour_utc:02d}z.pgrb2.0p25.f{forecast_hour:03d}"


def build_download_url(
    manifest: WeatherGfsNomadsSourceManifest,
    cycle_date_utc: str,
    cycle_hour_utc: int,
    forecast_hour: int,
) -> str:
    params = {
        "file": file_query_name(cycle_hour_utc, forecast_hour),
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
        "dir": f"/gfs.{cycle_date_utc}/{cycle_hour_utc:02d}/atmos",
    }
    return f"{manifest.api_base_url}?{urllib.parse.urlencode(params)}"


def with_retries(
    operation,
    *,
    request_retries: int,
    request_retry_delay_seconds: float,
):
    attempt = 0
    while True:
        attempt += 1
        try:
            return operation()
        except Exception:
            if attempt >= request_retries:
                raise
            time.sleep(request_retry_delay_seconds)


def normalize_local_listing_path(path: Path) -> Path:
    if path.is_dir():
        index_path = path / "index.html"
        if not index_path.is_file():
            raise RuntimeError(f"listing directory is missing index.html: {path}")
        return index_path
    if not path.exists():
        index_path = path / "index.html"
        if index_path.is_file():
            return index_path
    return path


def read_text_location(
    location: str,
    *,
    request_retries: int,
    request_retry_delay_seconds: float,
    timeout_seconds: float,
) -> str:
    if is_network_location(location):
        def load() -> str:
            with urllib.request.urlopen(location, timeout=timeout_seconds) as response:
                return response.read().decode("utf-8", "replace")

        return with_retries(
            load,
            request_retries=request_retries,
            request_retry_delay_seconds=request_retry_delay_seconds,
        )

    path = normalize_local_listing_path(Path(location))
    return path.read_text(encoding="utf-8")


def join_location(base_location: str, href: str) -> str:
    if is_network_location(base_location):
        return urllib.parse.urljoin(base_location, href)

    base_path = Path(base_location)
    if base_path.is_dir():
        base_dir = base_path
    elif not base_path.suffix and str(base_location).endswith((os.sep, "/", "\\")):
        base_dir = base_path
    else:
        base_dir = base_path.parent
    candidate = Path(href)
    if candidate.is_absolute():
        return str(candidate)
    return str((base_dir / href).resolve())


def extract_hrefs(html: str) -> List[str]:
    return HREF_RE.findall(html)


def latest_date_candidates(html: str) -> List[str]:
    dates = {match.group(1) for href in extract_hrefs(html) if (match := DATE_DIRECTORY_RE.match(href))}
    return sorted(dates, reverse=True)


def latest_cycle_candidates(html: str) -> List[int]:
    hours = {int(match.group(1)) for href in extract_hrefs(html) if (match := CYCLE_DIRECTORY_RE.match(href))}
    return sorted(hours, reverse=True)


def atmos_listing_has_forecast_hours(html: str, cycle_hour_utc: int, forecast_hours: List[int]) -> bool:
    for forecast_hour in forecast_hours:
        pattern = rf"gfs\.t{cycle_hour_utc:02d}z\.pgrb2\.0p25\.f{forecast_hour:03d}\b"
        if re.search(pattern, html) is None:
            return False
    return True


def discover_latest_available_cycle(
    manifest: WeatherGfsNomadsSourceManifest,
    *,
    request_retries: int,
    request_retry_delay_seconds: float,
    timeout_seconds: float,
) -> ResolvedCycle:
    if not manifest.cycle_listing_root:
        raise RuntimeError("latest_available cycle selection requires a cycle listing root")

    root_html = read_text_location(
        manifest.cycle_listing_root,
        request_retries=request_retries,
        request_retry_delay_seconds=request_retry_delay_seconds,
        timeout_seconds=timeout_seconds,
    )
    # "Latest" means the newest cycle that already exposes every requested forecast hour.
    for cycle_date_utc in latest_date_candidates(root_html):
        date_location = join_location(manifest.cycle_listing_root, f"gfs.{cycle_date_utc}/")
        date_html = read_text_location(
            date_location,
            request_retries=request_retries,
            request_retry_delay_seconds=request_retry_delay_seconds,
            timeout_seconds=timeout_seconds,
        )
        for cycle_hour_utc in latest_cycle_candidates(date_html):
            atmos_location = join_location(date_location, f"{cycle_hour_utc:02d}/atmos/")
            try:
                atmos_html = read_text_location(
                    atmos_location,
                    request_retries=request_retries,
                    request_retry_delay_seconds=request_retry_delay_seconds,
                    timeout_seconds=timeout_seconds,
                )
            except Exception:
                continue
            if atmos_listing_has_forecast_hours(atmos_html, cycle_hour_utc, manifest.forecast_hours):
                return ResolvedCycle(
                    selector="latest_available",
                    cycle_date_utc=cycle_date_utc,
                    cycle_hour_utc=cycle_hour_utc,
                    cycle_listing_root=manifest.cycle_listing_root,
                )

    raise RuntimeError(
        "could not discover a publish-ready GFS cycle that contains the requested forecast hours"
    )


def resolve_cycle(
    manifest: WeatherGfsNomadsSourceManifest,
    *,
    request_retries: int,
    request_retry_delay_seconds: float,
    timeout_seconds: float,
) -> ResolvedCycle:
    if manifest.cycle_selector == "explicit":
        assert manifest.cycle_date_utc is not None
        assert manifest.cycle_hour_utc is not None
        return ResolvedCycle(
            selector="explicit",
            cycle_date_utc=manifest.cycle_date_utc,
            cycle_hour_utc=manifest.cycle_hour_utc,
            cycle_listing_root=manifest.cycle_listing_root,
        )

    return discover_latest_available_cycle(
        manifest,
        request_retries=request_retries,
        request_retry_delay_seconds=request_retry_delay_seconds,
        timeout_seconds=timeout_seconds,
    )


def download_with_retries(
    url: str,
    destination: Path,
    *,
    request_retries: int,
    request_retry_delay_seconds: float,
    timeout_seconds: float,
) -> None:
    def load() -> bytes:
        with urllib.request.urlopen(url, timeout=timeout_seconds) as response:
            return response.read()

    payload = with_retries(
        load,
        request_retries=request_retries,
        request_retry_delay_seconds=request_retry_delay_seconds,
    )
    if not payload.startswith(b"GRIB"):
        raise RuntimeError(f"download did not return a GRIB payload: {url}")
    destination.write_bytes(payload)


def collect_existing_grib_paths(
    existing_grib_dir: Path,
    output_dir: Path,
    *,
    cycle_date_utc: str,
    cycle_hour_utc: int,
    forecast_hours: List[int],
) -> List[Path]:
    paths: List[Path] = []
    for forecast_hour in forecast_hours:
        source_path = (existing_grib_dir / output_basename(cycle_date_utc, cycle_hour_utc, forecast_hour)).resolve()
        if not source_path.is_file():
            raise RuntimeError(f"existing_grib_dir is missing expected file: {source_path}")
        destination_path = (output_dir / output_basename(cycle_date_utc, cycle_hour_utc, forecast_hour)).resolve()
        shutil.copyfile(source_path, destination_path)
        paths.append(destination_path)
    return paths


def download_grib_paths(
    manifest: WeatherGfsNomadsSourceManifest,
    output_dir: Path,
    *,
    cycle_date_utc: str,
    cycle_hour_utc: int,
    request_retries: int,
    request_retry_delay_seconds: float,
    timeout_seconds: float,
) -> List[Path]:
    paths: List[Path] = []
    for forecast_hour in manifest.forecast_hours:
        destination = output_dir / output_basename(cycle_date_utc, cycle_hour_utc, forecast_hour)
        download_with_retries(
            build_download_url(manifest, cycle_date_utc, cycle_hour_utc, forecast_hour),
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
    *,
    cycle_date_utc: str,
    cycle_hour_utc: int,
) -> Path:
    manifest_path = output_dir / "weather_grib_source.manifest"
    with manifest_path.open("w", newline="", encoding="utf-8") as output:
        output.write("format=wf_grib_weather_source_v1\n")
        output.write(f"target_grid={relative_path(output_dir, manifest.target_grid_path.resolve())}\n")
        output.write(f"grib_glob=gfs_0p25_{cycle_date_utc}_{cycle_hour_utc:02d}_f*.grb2\n")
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
    resolved_cycle: ResolvedCycle,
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
                "url": build_download_url(
                    manifest,
                    resolved_cycle.cycle_date_utc,
                    resolved_cycle.cycle_hour_utc,
                    forecast_hour,
                ),
            }
        )
    payload = {
        "cycle": {
            "selector": resolved_cycle.selector,
            "requested_date_utc": manifest.cycle_date_utc,
            "requested_hour_utc": manifest.cycle_hour_utc,
            "resolved_date_utc": resolved_cycle.cycle_date_utc,
            "resolved_hour_utc": resolved_cycle.cycle_hour_utc,
            "listing_root": resolved_cycle.cycle_listing_root,
        },
        "download": {
            "mode": download_mode,
            "api_base_url": manifest.api_base_url,
            "cycle_date_utc": resolved_cycle.cycle_date_utc,
            "cycle_hour_utc": resolved_cycle.cycle_hour_utc,
            "forecast_hours": manifest.forecast_hours,
            "bounding_box": {
                "leftlon": manifest.leftlon,
                "rightlon": manifest.rightlon,
                "toplat": manifest.toplat,
                "bottomlat": manifest.bottomlat,
            },
            "files": entries,
        },
    }
    metadata_path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")
    return metadata_path


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-manifest", required=True)
    parser.add_argument("--output-dir", required=True)
    parser.add_argument("--existing-grib-dir", default="")
    parser.add_argument("--cycle-listing-root", default="")
    parser.add_argument("--request-retries", type=int, default=3)
    parser.add_argument("--request-retry-delay-seconds", type=float, default=3.0)
    parser.add_argument("--timeout-seconds", type=float, default=60.0)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    manifest = load_manifest(Path(args.source_manifest).resolve(), trim(args.cycle_listing_root))
    output_dir = Path(args.output_dir).resolve()
    ensure_output_dir_ready(output_dir)

    resolved_cycle = resolve_cycle(
        manifest,
        request_retries=args.request_retries,
        request_retry_delay_seconds=args.request_retry_delay_seconds,
        timeout_seconds=args.timeout_seconds,
    )

    existing_grib_dir = trim(args.existing_grib_dir)
    if existing_grib_dir:
        grib_paths = collect_existing_grib_paths(
            Path(existing_grib_dir).resolve(),
            output_dir,
            cycle_date_utc=resolved_cycle.cycle_date_utc,
            cycle_hour_utc=resolved_cycle.cycle_hour_utc,
            forecast_hours=manifest.forecast_hours,
        )
        download_mode = "fixture"
    else:
        grib_paths = download_grib_paths(
            manifest,
            output_dir,
            cycle_date_utc=resolved_cycle.cycle_date_utc,
            cycle_hour_utc=resolved_cycle.cycle_hour_utc,
            request_retries=args.request_retries,
            request_retry_delay_seconds=args.request_retry_delay_seconds,
            timeout_seconds=args.timeout_seconds,
        )
        download_mode = "live"

    generated_manifest = write_generated_grib_manifest(
        manifest,
        output_dir,
        cycle_date_utc=resolved_cycle.cycle_date_utc,
        cycle_hour_utc=resolved_cycle.cycle_hour_utc,
    )
    metadata_path = write_metadata_json(
        manifest,
        resolved_cycle,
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
        f" cycle_selector={resolved_cycle.selector}"
        f" cycle_date_utc={resolved_cycle.cycle_date_utc}"
        f" cycle_hour_utc={resolved_cycle.cycle_hour_utc:02d}"
        f" files={len(grib_paths)}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
