from __future__ import annotations

import argparse
import csv
from dataclasses import dataclass
from pathlib import Path
from typing import Dict, List, Optional

try:
    import numpy
    import rasterio
    from rasterio.enums import Resampling
    from rasterio.transform import Affine
    from rasterio.warp import reproject
except ImportError as exc:  # pragma: no cover - smoke path covers the real import.
    raise SystemExit(
        "rasterio is not available. Run scripts/install_gis_deps.ps1 first."
    ) from exc


@dataclass
class WeatherGeoTiffSourceManifest:
    manifest_path: Path
    target_grid_path: Path
    frames_csv_path: Path
    wind_component_scale: float
    temp_c_scale: float
    rh_pct_scale: float
    precip_mmph_scale: float


@dataclass
class WeatherSourceFrame:
    time_s: float
    wind_u_mps_path: Path
    wind_v_mps_path: Path
    temp_c_path: Path
    rh_pct_path: Path
    precip_mmph_path: Path


def trim(value: str) -> str:
    return value.strip()


def parse_key_value_file(path: Path) -> Dict[str, str]:
    entries: Dict[str, str] = {}
    for line_number, raw_line in enumerate(path.read_text().splitlines(), start=1):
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


def load_manifest(manifest_path: Path) -> WeatherGeoTiffSourceManifest:
    entries = parse_key_value_file(manifest_path)
    if entries.get("format", "").lower() != "wf_geotiff_weather_source_v1":
        raise RuntimeError("weather source manifest format must be wf_geotiff_weather_source_v1")

    base_dir = manifest_path.parent

    def require_path(key: str) -> Path:
        if key not in entries:
            raise RuntimeError(f"missing required weather source manifest key: {key}")
        return resolve_path(base_dir, entries[key])

    return WeatherGeoTiffSourceManifest(
        manifest_path=manifest_path,
        target_grid_path=require_path("target_grid"),
        frames_csv_path=require_path("frames_csv"),
        wind_component_scale=float(entries.get("wind_component_scale", "1.0")),
        temp_c_scale=float(entries.get("temp_c_scale", "1.0")),
        rh_pct_scale=float(entries.get("rh_pct_scale", "1.0")),
        precip_mmph_scale=float(entries.get("precip_mmph_scale", "1.0")),
    )


def parse_frames_csv(path: Path) -> List[WeatherSourceFrame]:
    with path.open(newline="") as input_file:
        reader = csv.DictReader(input_file)
        expected_header = [
            "time_s",
            "wind_u_mps_path",
            "wind_v_mps_path",
            "temp_c_path",
            "rh_pct_path",
            "precip_mmph_path",
        ]
        if reader.fieldnames != expected_header:
            raise RuntimeError(
                "weather source frames csv header must be: "
                "time_s,wind_u_mps_path,wind_v_mps_path,temp_c_path,rh_pct_path,precip_mmph_path"
            )

        frames: List[WeatherSourceFrame] = []
        seen_times = set()
        base_dir = path.parent
        for row in reader:
            if row is None:
                continue
            time_s = float(row["time_s"])
            if time_s in seen_times:
                raise RuntimeError(f"weather source frames csv contains duplicate time_s={time_s:g}")
            seen_times.add(time_s)
            frames.append(
                WeatherSourceFrame(
                    time_s=time_s,
                    wind_u_mps_path=resolve_path(base_dir, row["wind_u_mps_path"]),
                    wind_v_mps_path=resolve_path(base_dir, row["wind_v_mps_path"]),
                    temp_c_path=resolve_path(base_dir, row["temp_c_path"]),
                    rh_pct_path=resolve_path(base_dir, row["rh_pct_path"]),
                    precip_mmph_path=resolve_path(base_dir, row["precip_mmph_path"]),
                )
            )

    if not frames:
        raise RuntimeError(f"weather source frames csv is empty: {path}")

    return frames


def ensure_output_dir_ready(path: Path) -> None:
    if path.exists():
        if not path.is_dir():
            raise RuntimeError(f"output path is not a directory: {path}")
        if any(path.iterdir()):
            raise RuntimeError(f"output directory must be empty: {path}")
    else:
        path.mkdir(parents=True, exist_ok=True)


def open_target_profile(path: Path) -> dict:
    with rasterio.open(path) as dataset:
        if dataset.crs is None:
            raise RuntimeError(f"target grid raster is missing a CRS: {path}")
        if not dataset.crs.is_projected:
            raise RuntimeError(f"target grid raster must use a projected CRS: {path}")
        transform = dataset.transform
        if not isinstance(transform, Affine) or transform.b != 0 or transform.d != 0:
            raise RuntimeError(f"target grid raster must be north-up without rotation: {path}")
        if abs(abs(transform.a) - abs(transform.e)) > 1.0e-6:
            raise RuntimeError(f"target grid raster must use square pixels: {path}")
        return {
            "width": dataset.width,
            "height": dataset.height,
            "count": 1,
            "crs": dataset.crs,
            "transform": dataset.transform,
        }


def reproject_array(path: Path, target: dict) -> tuple[numpy.ndarray, Optional[float]]:
    with rasterio.open(path) as dataset:
        if dataset.crs is None:
            raise RuntimeError(f"weather source raster is missing a CRS: {path}")
        destination = numpy.empty((target["height"], target["width"]), dtype=dataset.dtypes[0])
        fill_value = dataset.nodata if dataset.nodata is not None else 0
        destination.fill(fill_value)
        reproject(
            source=rasterio.band(dataset, 1),
            destination=destination,
            src_transform=dataset.transform,
            src_crs=dataset.crs,
            src_nodata=dataset.nodata,
            dst_transform=target["transform"],
            dst_crs=target["crs"],
            dst_nodata=dataset.nodata,
            resampling=Resampling.bilinear,
        )
        return destination, dataset.nodata


def write_arc_ascii(path: Path, array: numpy.ndarray, transform: Affine, nodata: float) -> None:
    xllcorner = transform.c
    yllcorner = transform.f + transform.e * array.shape[0]
    cellsize = abs(transform.a)
    with path.open("w", newline="") as output:
        output.write(f"ncols {array.shape[1]}\n")
        output.write(f"nrows {array.shape[0]}\n")
        output.write(f"xllcorner {xllcorner:g}\n")
        output.write(f"yllcorner {yllcorner:g}\n")
        output.write(f"cellsize {cellsize:g}\n")
        output.write(f"NODATA_value {nodata:g}\n")
        for row in range(array.shape[0]):
            output.write(" ".join(f"{float(value):g}" for value in array[row, :]))
            output.write("\n")


def validate_weather_array(array: numpy.ndarray, nodata: Optional[float], scale: float, field_name: str) -> None:
    float_array = array.astype("float64")
    if not numpy.all(numpy.isfinite(float_array)):
        raise RuntimeError(f"aligned weather raster contains NaN or infinity in {field_name}")
    if nodata is not None:
        nodata_mask = numpy.isclose(float_array, float(nodata))
        if numpy.any(nodata_mask):
            raise RuntimeError(f"aligned weather raster still contains nodata in {field_name}")

    scaled = float_array * scale
    if field_name == "rh_pct":
        if numpy.any(scaled < 0.0) or numpy.any(scaled > 100.0):
            raise RuntimeError("aligned weather raster contains rh_pct outside [0, 100]")
    if field_name == "precip_mmph":
        if numpy.any(scaled < 0.0):
            raise RuntimeError("aligned weather raster contains negative precipitation")


def write_weather_manifest(manifest: WeatherGeoTiffSourceManifest, output_dir: Path) -> Path:
    output_path = output_dir / "weather.manifest"
    with output_path.open("w", newline="") as output:
        output.write("format=wf_weather_manifest_v1\n")
        output.write("frames_csv=weather_frames.csv\n")
        if manifest.wind_component_scale != 1.0:
            output.write(f"wind_component_scale={manifest.wind_component_scale:g}\n")
        if manifest.temp_c_scale != 1.0:
            output.write(f"temp_c_scale={manifest.temp_c_scale:g}\n")
        if manifest.rh_pct_scale != 1.0:
            output.write(f"rh_pct_scale={manifest.rh_pct_scale:g}\n")
        if manifest.precip_mmph_scale != 1.0:
            output.write(f"precip_mmph_scale={manifest.precip_mmph_scale:g}\n")
    return output_path


def write_frames_csv(output_dir: Path, frames: List[WeatherSourceFrame]) -> Path:
    output_path = output_dir / "weather_frames.csv"
    with output_path.open("w", newline="") as output:
        writer = csv.writer(output)
        writer.writerow(
            [
                "time_s",
                "wind_u_mps_path",
                "wind_v_mps_path",
                "temp_c_path",
                "rh_pct_path",
                "precip_mmph_path",
            ]
        )
        for frame_index, frame in enumerate(frames):
            writer.writerow(
                [
                    f"{frame.time_s:g}",
                    f"frame{frame_index:04d}_wind_u_mps.asc",
                    f"frame{frame_index:04d}_wind_v_mps.asc",
                    f"frame{frame_index:04d}_temp_c.asc",
                    f"frame{frame_index:04d}_rh_pct.asc",
                    f"frame{frame_index:04d}_precip_mmph.asc",
                ]
            )
    return output_path


def prepare(manifest: WeatherGeoTiffSourceManifest, output_dir: Path) -> dict:
    ensure_output_dir_ready(output_dir)
    target = open_target_profile(manifest.target_grid_path)
    frames = parse_frames_csv(manifest.frames_csv_path)

    weather_fields = [
        ("wind_u_mps", "wind_u_mps_path", manifest.wind_component_scale),
        ("wind_v_mps", "wind_v_mps_path", manifest.wind_component_scale),
        ("temp_c", "temp_c_path", manifest.temp_c_scale),
        ("rh_pct", "rh_pct_path", manifest.rh_pct_scale),
        ("precip_mmph", "precip_mmph_path", manifest.precip_mmph_scale),
    ]

    for frame_index, frame in enumerate(frames):
        for field_name, field_attr, scale in weather_fields:
            source_path = getattr(frame, field_attr)
            array, nodata = reproject_array(source_path, target)
            validate_weather_array(array, nodata, scale, field_name)
            write_arc_ascii(
                output_dir / f"frame{frame_index:04d}_{field_name}.asc",
                array,
                target["transform"],
                float(nodata if nodata is not None else -9999.0),
            )

    weather_manifest = write_weather_manifest(manifest, output_dir)
    generated_frames_csv = write_frames_csv(output_dir, frames)
    return {
        "weather_manifest": weather_manifest,
        "generated_frames_csv": generated_frames_csv,
        "frame_count": len(frames),
        "width": target["width"],
        "height": target["height"],
        "cell_size_m": abs(target["transform"].a),
    }


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-manifest", required=True)
    parser.add_argument("--output-dir", required=True)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    manifest = load_manifest(Path(args.source_manifest).resolve())
    output_dir = Path(args.output_dir).resolve()
    result = prepare(manifest, output_dir)
    print(
        "GEOTIFF_WEATHER_READY"
        f" source_manifest={manifest.manifest_path}"
        f" weather_manifest={result['weather_manifest']}"
        f" frames={result['frame_count']}"
        f" width={result['width']}"
        f" height={result['height']}"
        f" cell_size_m={result['cell_size_m']:g}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
