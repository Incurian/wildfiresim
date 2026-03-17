from __future__ import annotations

import argparse
import csv
import os
from dataclasses import dataclass
from pathlib import Path
from typing import Dict, List, Optional

try:
    import rasterio
except ImportError as exc:  # pragma: no cover - smoke path covers the real import.
    raise SystemExit(
        "rasterio is not available. Run scripts/install_gis_deps.ps1 first."
    ) from exc


GRIB_SUFFIXES = {".grb", ".grb2", ".grib", ".grib2"}
WEATHER_FIELD_ORDER = [
    "wind_u_mps",
    "wind_v_mps",
    "temp_c",
    "rh_pct",
    "precip_mmph",
]


@dataclass(frozen=True)
class FieldMatchSpec:
    element: str
    short_name: str
    expected_unit: str
    comment_contains: Optional[str]
    pds_pdtn: Optional[str]


@dataclass
class WeatherGribSourceManifest:
    manifest_path: Path
    target_grid_path: Path
    grib_glob: str
    field_specs: Dict[str, FieldMatchSpec]
    wind_component_scale: float
    temp_c_scale: float
    rh_pct_scale: float
    precip_mmph_scale: float


@dataclass(frozen=True)
class BandCandidate:
    path: Path
    band: int
    valid_time_s: int
    element: str
    short_name: str
    unit: str
    comment: str
    pds_pdtn: Optional[str]


DEFAULT_FIELD_SPECS: Dict[str, FieldMatchSpec] = {
    "wind_u_mps": FieldMatchSpec(
        element="UGRD",
        short_name="10-HTGL",
        expected_unit="[m/s]",
        comment_contains="u-component of wind",
        pds_pdtn=None,
    ),
    "wind_v_mps": FieldMatchSpec(
        element="VGRD",
        short_name="10-HTGL",
        expected_unit="[m/s]",
        comment_contains="v-component of wind",
        pds_pdtn=None,
    ),
    "temp_c": FieldMatchSpec(
        element="TMP",
        short_name="2-HTGL",
        expected_unit="[C]",
        comment_contains="temperature",
        pds_pdtn=None,
    ),
    "rh_pct": FieldMatchSpec(
        element="RH",
        short_name="2-HTGL",
        expected_unit="[%]",
        comment_contains="relative humidity",
        pds_pdtn=None,
    ),
    "precip_mmph": FieldMatchSpec(
        element="PRATE",
        short_name="0-SFC",
        expected_unit="[kg/(m^2 s)]",
        comment_contains="precipitation rate",
        pds_pdtn="0",
    ),
}


def trim(value: str) -> str:
    return value.strip()


def ensure_gdal_data() -> Optional[Path]:
    configured = os.environ.get("GDAL_DATA")
    if configured:
        return Path(configured)
    candidate = Path(rasterio.__file__).resolve().parent / "gdal_data"
    if candidate.is_dir():
        os.environ["GDAL_DATA"] = str(candidate)
        return candidate
    return None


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


def load_manifest(manifest_path: Path) -> WeatherGribSourceManifest:
    entries = parse_key_value_file(manifest_path)
    if entries.get("format", "").lower() != "wf_grib_weather_source_v1":
        raise RuntimeError("weather grib source manifest format must be wf_grib_weather_source_v1")

    base_dir = manifest_path.parent
    if "target_grid" not in entries:
        raise RuntimeError("missing required weather grib source manifest key: target_grid")
    if "grib_glob" not in entries:
        raise RuntimeError("missing required weather grib source manifest key: grib_glob")

    def field_spec(field_name: str) -> FieldMatchSpec:
        default = DEFAULT_FIELD_SPECS[field_name]
        return FieldMatchSpec(
            element=entries.get(f"{field_name}_element", default.element),
            short_name=entries.get(f"{field_name}_short_name", default.short_name),
            expected_unit=entries.get(f"{field_name}_expected_unit", default.expected_unit),
            comment_contains=entries.get(f"{field_name}_comment_contains", default.comment_contains or "") or None,
            pds_pdtn=entries.get(f"{field_name}_pds_pdtn", default.pds_pdtn or "") or None,
        )

    return WeatherGribSourceManifest(
        manifest_path=manifest_path,
        target_grid_path=resolve_path(base_dir, entries["target_grid"]),
        grib_glob=entries["grib_glob"],
        field_specs={field_name: field_spec(field_name) for field_name in WEATHER_FIELD_ORDER},
        wind_component_scale=float(entries.get("wind_component_scale", "1.0")),
        temp_c_scale=float(entries.get("temp_c_scale", "1.0")),
        rh_pct_scale=float(entries.get("rh_pct_scale", "1.0")),
        precip_mmph_scale=float(entries.get("precip_mmph_scale", "1.0")),
    )


def discover_grib_paths(manifest: WeatherGribSourceManifest) -> List[Path]:
    matches = sorted(manifest.manifest_path.parent.glob(manifest.grib_glob))
    grib_paths = [path.resolve() for path in matches if path.is_file() and path.suffix.lower() in GRIB_SUFFIXES]
    if not grib_paths:
        raise RuntimeError(
            f"weather grib source manifest did not resolve any local GRIB files: {manifest.grib_glob}"
        )
    return grib_paths


def parse_valid_time_s(tags: Dict[str, str]) -> int:
    valid_time = tags.get("GRIB_VALID_TIME")
    if valid_time:
        return int(valid_time)
    ref_time = tags.get("GRIB_REF_TIME")
    forecast_seconds = tags.get("GRIB_FORECAST_SECONDS")
    if ref_time is None or forecast_seconds is None:
        raise RuntimeError("grib band is missing both GRIB_VALID_TIME and GRIB_REF_TIME/GRIB_FORECAST_SECONDS")
    return int(ref_time) + int(forecast_seconds)


def iter_band_candidates(grib_paths: List[Path]) -> List[BandCandidate]:
    candidates: List[BandCandidate] = []
    for grib_path in grib_paths:
        with rasterio.open(grib_path) as dataset:
            for band in dataset.indexes:
                tags = dataset.tags(band)
                candidates.append(
                    BandCandidate(
                        path=grib_path,
                        band=band,
                        valid_time_s=parse_valid_time_s(tags),
                        element=tags.get("GRIB_ELEMENT", ""),
                        short_name=tags.get("GRIB_SHORT_NAME", ""),
                        unit=tags.get("GRIB_UNIT", ""),
                        comment=tags.get("GRIB_COMMENT", ""),
                        pds_pdtn=tags.get("GRIB_PDS_PDTN"),
                    )
                )
    if not candidates:
        raise RuntimeError("no GRIB bands were discovered from the selected input files")
    return candidates


def matches_field_spec(candidate: BandCandidate, spec: FieldMatchSpec) -> bool:
    if candidate.element != spec.element:
        return False
    if candidate.short_name != spec.short_name:
        return False
    if spec.pds_pdtn is not None and candidate.pds_pdtn != spec.pds_pdtn:
        return False
    if spec.comment_contains is not None and spec.comment_contains.lower() not in candidate.comment.lower():
        return False
    return True


def validate_candidate_unit(field_name: str, candidate: BandCandidate, spec: FieldMatchSpec) -> None:
    if candidate.unit != spec.expected_unit:
        raise RuntimeError(
            f"unsupported GRIB unit for {field_name}: expected {spec.expected_unit}, got {candidate.unit}"
        )


def discover_frames(
    manifest: WeatherGribSourceManifest,
    candidates: List[BandCandidate],
) -> List[tuple[int, Dict[str, BandCandidate]]]:
    frames: Dict[int, Dict[str, BandCandidate]] = {}

    for candidate in candidates:
        matched_fields = [
            field_name
            for field_name, spec in manifest.field_specs.items()
            if matches_field_spec(candidate, spec)
        ]
        if not matched_fields:
            continue
        if len(matched_fields) > 1:
            raise RuntimeError(
                f"grib band matched multiple weather fields unexpectedly: {candidate.path.name} band {candidate.band}"
            )

        field_name = matched_fields[0]
        spec = manifest.field_specs[field_name]
        validate_candidate_unit(field_name, candidate, spec)
        frame_fields = frames.setdefault(candidate.valid_time_s, {})
        if field_name in frame_fields:
            previous = frame_fields[field_name]
            raise RuntimeError(
                "duplicate grib matches for "
                f"{field_name} at valid_time={candidate.valid_time_s}: "
                f"{previous.path.name} band {previous.band} and {candidate.path.name} band {candidate.band}"
            )
        frame_fields[field_name] = candidate

    if not frames:
        raise RuntimeError("no GRIB bands matched the configured weather field selectors")

    sorted_frames = sorted(frames.items(), key=lambda item: item[0])
    first_valid_time_s = sorted_frames[0][0]
    for valid_time_s, frame_fields in sorted_frames:
        missing = [field_name for field_name in WEATHER_FIELD_ORDER if field_name not in frame_fields]
        if missing:
            missing_text = ", ".join(missing)
            raise RuntimeError(f"grib valid time {valid_time_s} is missing required weather fields: {missing_text}")
        if valid_time_s < first_valid_time_s:
            raise RuntimeError("grib valid times must sort monotonically")
    return sorted_frames


def write_generated_manifest(manifest: WeatherGribSourceManifest, output_dir: Path) -> Path:
    output_path = output_dir / "weather_raster_source.manifest"
    with output_path.open("w", newline="", encoding="utf-8") as output:
        output.write("format=wf_raster_weather_source_v1\n")
        output.write(f"target_grid_path={relative_path(output_dir, manifest.target_grid_path.resolve())}\n")
        output.write("frames_csv=weather_raster_frames.csv\n")
        if manifest.wind_component_scale != 1.0:
            output.write(f"wind_component_scale={manifest.wind_component_scale:g}\n")
        if manifest.temp_c_scale != 1.0:
            output.write(f"temp_c_scale={manifest.temp_c_scale:g}\n")
        if manifest.rh_pct_scale != 1.0:
            output.write(f"rh_pct_scale={manifest.rh_pct_scale:g}\n")
        if manifest.precip_mmph_scale != 1.0:
            output.write(f"precip_mmph_scale={manifest.precip_mmph_scale:g}\n")
    return output_path


def write_generated_frames_csv(
    output_dir: Path,
    frames: List[tuple[int, Dict[str, BandCandidate]]],
) -> Path:
    output_path = output_dir / "weather_raster_frames.csv"
    # Runtime weather manifests use elapsed seconds from the first frame, not absolute valid times.
    start_valid_time_s = frames[0][0]
    with output_path.open("w", newline="", encoding="utf-8") as output:
        writer = csv.writer(output)
        writer.writerow(
            [
                "time_s",
                "wind_u_mps_path",
                "wind_u_mps_subdataset",
                "wind_u_mps_band",
                "wind_v_mps_path",
                "wind_v_mps_subdataset",
                "wind_v_mps_band",
                "temp_c_path",
                "temp_c_subdataset",
                "temp_c_band",
                "rh_pct_path",
                "rh_pct_subdataset",
                "rh_pct_band",
                "precip_mmph_path",
                "precip_mmph_subdataset",
                "precip_mmph_band",
            ]
        )
        for valid_time_s, frame_fields in frames:
            time_s = valid_time_s - start_valid_time_s

            def selector_columns(field_name: str) -> List[str]:
                candidate = frame_fields[field_name]
                return [
                    relative_path(output_dir, candidate.path),
                    "",
                    str(candidate.band),
                ]

            writer.writerow(
                [str(time_s)]
                + selector_columns("wind_u_mps")
                + selector_columns("wind_v_mps")
                + selector_columns("temp_c")
                + selector_columns("rh_pct")
                + selector_columns("precip_mmph")
            )
    return output_path


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-manifest", required=True)
    parser.add_argument("--output-dir", required=True)
    return parser.parse_args()


def main() -> int:
    ensure_gdal_data()
    args = parse_args()
    manifest = load_manifest(Path(args.source_manifest).resolve())
    output_dir = Path(args.output_dir).resolve()
    ensure_output_dir_ready(output_dir)

    grib_paths = discover_grib_paths(manifest)
    candidates = iter_band_candidates(grib_paths)
    frames = discover_frames(manifest, candidates)
    generated_manifest = write_generated_manifest(manifest, output_dir)
    generated_frames_csv = write_generated_frames_csv(output_dir, frames)

    print(
        "GRIB_WEATHER_READY"
        f" source_manifest={manifest.manifest_path}"
        f" generated_manifest={generated_manifest}"
        f" generated_frames_csv={generated_frames_csv}"
        f" grib_files={len(grib_paths)}"
        f" frames={len(frames)}"
        f" start_valid_time_s={frames[0][0]}"
        f" end_valid_time_s={frames[-1][0]}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
