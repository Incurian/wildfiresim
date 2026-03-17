from __future__ import annotations

import argparse
import csv
import os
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


NETCDF_SUFFIXES = {".nc", ".nc4", ".cdf"}


@dataclass(frozen=True)
class RasterSelector:
    path: Path
    subdataset: Optional[str]
    band: int


@dataclass
class WeatherRasterSourceManifest:
    manifest_path: Path
    format_name: str
    target_grid: RasterSelector
    frames_csv_path: Path
    wind_component_scale: float
    temp_c_scale: float
    rh_pct_scale: float
    precip_mmph_scale: float


@dataclass
class WeatherSourceFrame:
    time_s: float
    wind_u_mps: RasterSelector
    wind_v_mps: RasterSelector
    temp_c: RasterSelector
    rh_pct: RasterSelector
    precip_mmph: RasterSelector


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


def parse_positive_band(value: str, *, key_name: str) -> int:
    band = int(value)
    if band < 1:
        raise RuntimeError(f"{key_name} must be a positive 1-based band index")
    return band


def parse_optional_band(value: str, *, key_name: str) -> int:
    return 1 if not trim(value) else parse_positive_band(value, key_name=key_name)


def sanitize_nodata(value: Optional[float]) -> Optional[float]:
    if value is None:
        return None
    nodata = float(value)
    return nodata if numpy.isfinite(nodata) else None


def selector_open_path(selector: RasterSelector) -> str:
    resolved_path = selector.path.resolve()
    if selector.subdataset is None:
        return str(resolved_path)
    if selector.path.suffix.lower() in NETCDF_SUFFIXES:
        return f'NETCDF:"{resolved_path}":{selector.subdataset}'
    raise RuntimeError(
        f"weather source subdataset selection currently only supports NetCDF container paths: {selector.path}"
    )


def load_manifest(manifest_path: Path) -> WeatherRasterSourceManifest:
    entries = parse_key_value_file(manifest_path)
    format_name = entries.get("format", "").lower()
    base_dir = manifest_path.parent

    def require_path(key: str) -> Path:
        if key not in entries:
            raise RuntimeError(f"missing required weather source manifest key: {key}")
        return resolve_path(base_dir, entries[key])

    if format_name == "wf_geotiff_weather_source_v1":
        target_grid = RasterSelector(
            path=require_path("target_grid"),
            subdataset=None,
            band=1,
        )
    elif format_name == "wf_raster_weather_source_v1":
        target_grid = RasterSelector(
            path=require_path("target_grid_path"),
            subdataset=trim(entries["target_grid_subdataset"]) if "target_grid_subdataset" in entries else None,
            band=parse_optional_band(entries.get("target_grid_band", "1"), key_name="target_grid_band"),
        )
    else:
        raise RuntimeError(
            "weather source manifest format must be wf_geotiff_weather_source_v1 or wf_raster_weather_source_v1"
        )

    if "frames_csv" not in entries:
        raise RuntimeError("missing required weather source manifest key: frames_csv")

    return WeatherRasterSourceManifest(
        manifest_path=manifest_path,
        format_name=format_name,
        target_grid=target_grid,
        frames_csv_path=resolve_path(base_dir, entries["frames_csv"]),
        wind_component_scale=float(entries.get("wind_component_scale", "1.0")),
        temp_c_scale=float(entries.get("temp_c_scale", "1.0")),
        rh_pct_scale=float(entries.get("rh_pct_scale", "1.0")),
        precip_mmph_scale=float(entries.get("precip_mmph_scale", "1.0")),
    )


def parse_frames_csv(path: Path, *, format_name: str) -> List[WeatherSourceFrame]:
    with path.open(newline="", encoding="utf-8") as input_file:
        reader = csv.DictReader(input_file)
        base_dir = path.parent
        seen_times = set()
        frames: List[WeatherSourceFrame] = []

        if format_name == "wf_geotiff_weather_source_v1":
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
                        wind_u_mps=RasterSelector(resolve_path(base_dir, row["wind_u_mps_path"]), None, 1),
                        wind_v_mps=RasterSelector(resolve_path(base_dir, row["wind_v_mps_path"]), None, 1),
                        temp_c=RasterSelector(resolve_path(base_dir, row["temp_c_path"]), None, 1),
                        rh_pct=RasterSelector(resolve_path(base_dir, row["rh_pct_path"]), None, 1),
                        precip_mmph=RasterSelector(resolve_path(base_dir, row["precip_mmph_path"]), None, 1),
                    )
                )
        else:
            expected_header = [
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
            if reader.fieldnames != expected_header:
                raise RuntimeError(
                    "weather raster source frames csv header must be: "
                    "time_s,wind_u_mps_path,wind_u_mps_subdataset,wind_u_mps_band,"
                    "wind_v_mps_path,wind_v_mps_subdataset,wind_v_mps_band,"
                    "temp_c_path,temp_c_subdataset,temp_c_band,"
                    "rh_pct_path,rh_pct_subdataset,rh_pct_band,"
                    "precip_mmph_path,precip_mmph_subdataset,precip_mmph_band"
                )

            def selector(row: dict[str, str], prefix: str) -> RasterSelector:
                return RasterSelector(
                    path=resolve_path(base_dir, row[f"{prefix}_path"]),
                    subdataset=trim(row[f"{prefix}_subdataset"]) or None,
                    band=parse_optional_band(row[f"{prefix}_band"], key_name=f"{prefix}_band"),
                )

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
                        wind_u_mps=selector(row, "wind_u_mps"),
                        wind_v_mps=selector(row, "wind_v_mps"),
                        temp_c=selector(row, "temp_c"),
                        rh_pct=selector(row, "rh_pct"),
                        precip_mmph=selector(row, "precip_mmph"),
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


def open_target_profile(selector: RasterSelector) -> dict:
    with rasterio.open(selector_open_path(selector)) as dataset:
        if dataset.crs is None:
            raise RuntimeError(f"target grid raster is missing a CRS: {selector.path}")
        if not dataset.crs.is_projected:
            raise RuntimeError(f"target grid raster must use a projected CRS: {selector.path}")
        transform = dataset.transform
        if not isinstance(transform, Affine) or transform.b != 0 or transform.d != 0:
            raise RuntimeError(f"target grid raster must be north-up without rotation: {selector.path}")
        if abs(abs(transform.a) - abs(transform.e)) > 1.0e-6:
            raise RuntimeError(f"target grid raster must use square pixels: {selector.path}")
        return {
            "width": dataset.width,
            "height": dataset.height,
            "count": 1,
            "crs": dataset.crs,
            "transform": dataset.transform,
        }


def reproject_array(selector: RasterSelector, target: dict) -> tuple[numpy.ndarray, Optional[float]]:
    with rasterio.open(selector_open_path(selector)) as dataset:
        if dataset.crs is None:
            raise RuntimeError(f"weather source raster is missing a CRS: {selector.path}")
        if selector.band > dataset.count:
            raise RuntimeError(
                f"weather source raster band {selector.band} exceeds dataset band count {dataset.count}: {selector.path}"
            )
        nodata = sanitize_nodata(dataset.nodata)
        destination = numpy.empty((target["height"], target["width"]), dtype=dataset.dtypes[selector.band - 1])
        fill_value = nodata if nodata is not None else 0
        destination.fill(fill_value)
        reproject(
            source=rasterio.band(dataset, selector.band),
            destination=destination,
            src_transform=dataset.transform,
            src_crs=dataset.crs,
            src_nodata=nodata,
            dst_transform=target["transform"],
            dst_crs=target["crs"],
            dst_nodata=nodata,
            resampling=Resampling.bilinear,
        )
        return destination, nodata


def write_arc_ascii(path: Path, array: numpy.ndarray, transform: Affine, nodata: float) -> None:
    xllcorner = transform.c
    # Arc ASCII stores the lower-left corner; rasterio's affine is top-left, so shift by nrows * pixel_height.
    yllcorner = transform.f + transform.e * array.shape[0]
    cellsize = abs(transform.a)
    with path.open("w", newline="", encoding="utf-8") as output:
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


def write_weather_manifest(manifest: WeatherRasterSourceManifest, output_dir: Path) -> Path:
    output_path = output_dir / "weather.manifest"
    with output_path.open("w", newline="", encoding="utf-8") as output:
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
    with output_path.open("w", newline="", encoding="utf-8") as output:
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


def prepare(manifest: WeatherRasterSourceManifest, output_dir: Path) -> dict:
    ensure_output_dir_ready(output_dir)
    target = open_target_profile(manifest.target_grid)
    frames = parse_frames_csv(manifest.frames_csv_path, format_name=manifest.format_name)

    weather_fields = [
        ("wind_u_mps", "wind_u_mps", manifest.wind_component_scale),
        ("wind_v_mps", "wind_v_mps", manifest.wind_component_scale),
        ("temp_c", "temp_c", manifest.temp_c_scale),
        ("rh_pct", "rh_pct", manifest.rh_pct_scale),
        ("precip_mmph", "precip_mmph", manifest.precip_mmph_scale),
    ]

    for frame_index, frame in enumerate(frames):
        for field_name, field_attr, scale in weather_fields:
            selector = getattr(frame, field_attr)
            array, nodata = reproject_array(selector, target)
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
        "source_format": manifest.format_name,
    }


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
    result = prepare(manifest, output_dir)
    print(
        "RASTER_WEATHER_READY"
        f" source_manifest={manifest.manifest_path}"
        f" source_format={result['source_format']}"
        f" weather_manifest={result['weather_manifest']}"
        f" frames={result['frame_count']}"
        f" width={result['width']}"
        f" height={result['height']}"
        f" cell_size_m={result['cell_size_m']:g}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
