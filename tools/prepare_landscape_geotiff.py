from __future__ import annotations

import argparse
import shutil
from dataclasses import dataclass
from pathlib import Path
from typing import Dict, Optional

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
class GeoTiffSourceManifest:
    manifest_path: Path
    target_grid_path: Path
    vegetation_id_path: Path
    fuel_mapping_csv_path: Path
    elevation_m_path: Path
    canopy_cover_path: Path
    canopy_base_height_m_path: Path
    canopy_bulk_density_path: Path
    burnable_mask_path: Optional[Path]
    slope_x_path: Optional[Path]
    slope_y_path: Optional[Path]
    slope_degrees_path: Optional[Path]
    aspect_degrees_path: Optional[Path]
    derive_slope_from_elevation: bool
    canopy_cover_scale: float
    canopy_base_height_scale: float
    canopy_bulk_density_scale: float
    slope_component_scale: float
    fuel_model_id_nodata: int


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


def parse_bool(value: str) -> bool:
    lowered = trim(value).lower()
    if lowered in {"1", "true", "yes"}:
        return True
    if lowered in {"0", "false", "no"}:
        return False
    raise RuntimeError(f"invalid boolean value: {value}")


def resolve_path(base_dir: Path, value: str) -> Path:
    path = Path(value)
    return path if path.is_absolute() else base_dir / path


def load_manifest(manifest_path: Path) -> GeoTiffSourceManifest:
    entries = parse_key_value_file(manifest_path)
    if entries.get("format", "").lower() != "wf_geotiff_landscape_source_v1":
        raise RuntimeError("GeoTIFF source manifest format must be wf_geotiff_landscape_source_v1")

    base_dir = manifest_path.parent

    def require_path(key: str) -> Path:
        if key not in entries:
            raise RuntimeError(f"missing required GeoTIFF source manifest key: {key}")
        return resolve_path(base_dir, entries[key])

    burnable_mask_path = resolve_path(base_dir, entries["burnable_mask"]) if "burnable_mask" in entries else None
    slope_x_path = resolve_path(base_dir, entries["slope_x"]) if "slope_x" in entries else None
    slope_y_path = resolve_path(base_dir, entries["slope_y"]) if "slope_y" in entries else None
    slope_degrees_path = resolve_path(base_dir, entries["slope_degrees"]) if "slope_degrees" in entries else None
    aspect_degrees_path = resolve_path(base_dir, entries["aspect_degrees"]) if "aspect_degrees" in entries else None
    derive_slope_from_elevation = parse_bool(entries.get("derive_slope_from_elevation", "false"))

    has_direct = slope_x_path is not None or slope_y_path is not None
    has_aspect = slope_degrees_path is not None or aspect_degrees_path is not None
    slope_mode_count = int(has_direct) + int(has_aspect) + int(derive_slope_from_elevation)
    if slope_mode_count != 1:
        raise RuntimeError("GeoTIFF source manifest must specify exactly one slope mode")
    if has_direct and (slope_x_path is None or slope_y_path is None):
        raise RuntimeError("direct slope mode requires both slope_x and slope_y")
    if has_aspect and (slope_degrees_path is None or aspect_degrees_path is None):
        raise RuntimeError("slope/aspect mode requires both slope_degrees and aspect_degrees")

    return GeoTiffSourceManifest(
        manifest_path=manifest_path,
        target_grid_path=require_path("target_grid"),
        vegetation_id_path=require_path("vegetation_id"),
        fuel_mapping_csv_path=require_path("fuel_mapping_csv"),
        elevation_m_path=require_path("elevation_m"),
        canopy_cover_path=require_path("canopy_cover"),
        canopy_base_height_m_path=require_path("canopy_base_height_m"),
        canopy_bulk_density_path=require_path("canopy_bulk_density"),
        burnable_mask_path=burnable_mask_path,
        slope_x_path=slope_x_path,
        slope_y_path=slope_y_path,
        slope_degrees_path=slope_degrees_path,
        aspect_degrees_path=aspect_degrees_path,
        derive_slope_from_elevation=derive_slope_from_elevation,
        canopy_cover_scale=float(entries.get("canopy_cover_scale", "1.0")),
        canopy_base_height_scale=float(entries.get("canopy_base_height_scale", "1.0")),
        canopy_bulk_density_scale=float(entries.get("canopy_bulk_density_scale", "1.0")),
        slope_component_scale=float(entries.get("slope_component_scale", "1.0")),
        fuel_model_id_nodata=int(entries.get("fuel_model_id_nodata", "99")),
    )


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
            "dtype": dataset.dtypes[0],
        }


def reproject_array(path: Path, target: dict, *, categorical: bool) -> tuple[numpy.ndarray, Optional[float], str]:
    with rasterio.open(path) as dataset:
        destination_dtype = dataset.dtypes[0]
        destination = numpy.empty((target["height"], target["width"]), dtype=destination_dtype)
        destination.fill(dataset.nodata if dataset.nodata is not None else 0)
        reproject(
            source=rasterio.band(dataset, 1),
            destination=destination,
            src_transform=dataset.transform,
            src_crs=dataset.crs,
            src_nodata=dataset.nodata,
            dst_transform=target["transform"],
            dst_crs=target["crs"],
            dst_nodata=dataset.nodata,
            resampling=Resampling.nearest if categorical else Resampling.bilinear,
        )
        return destination, dataset.nodata, destination_dtype


def write_arc_ascii(path: Path, array: numpy.ndarray, transform: Affine, nodata: float, *, integer_output: bool) -> None:
    xllcorner = transform.c
    # Arc ASCII stores the lower-left corner; rasterio's affine is top-left, so shift by nrows * pixel_height.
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
            values = []
            for col in range(array.shape[1]):
                value = array[row, col]
                if integer_output:
                    values.append(str(int(round(float(value)))))
                else:
                    values.append(f"{float(value):g}")
            output.write(" ".join(values))
            output.write("\n")


def write_vegetation_source_manifest(manifest: GeoTiffSourceManifest, output_dir: Path) -> Path:
    output_path = output_dir / "vegetation_source.manifest"
    with output_path.open("w", newline="") as output:
        output.write("format=wf_vegetation_source_manifest_v1\n")
        output.write("vegetation_id=vegetation_id.asc\n")
        output.write("fuel_mapping_csv=fuel_mapping.csv\n")
        output.write("elevation_m=elevation_m.asc\n")
        output.write("canopy_cover=canopy_cover.asc\n")
        if manifest.canopy_cover_scale != 1.0:
            output.write(f"canopy_cover_scale={manifest.canopy_cover_scale:g}\n")
        output.write("canopy_base_height_m=canopy_base_height_m.asc\n")
        if manifest.canopy_base_height_scale != 1.0:
            output.write(f"canopy_base_height_scale={manifest.canopy_base_height_scale:g}\n")
        output.write("canopy_bulk_density=canopy_bulk_density.asc\n")
        if manifest.canopy_bulk_density_scale != 1.0:
            output.write(f"canopy_bulk_density_scale={manifest.canopy_bulk_density_scale:g}\n")
        output.write(f"fuel_model_id_nodata={manifest.fuel_model_id_nodata}\n")
        if manifest.burnable_mask_path is not None:
            output.write("burnable_mask=burnable_mask.asc\n")
        if manifest.slope_x_path is not None and manifest.slope_y_path is not None:
            output.write("slope_x=slope_x.asc\n")
            output.write("slope_y=slope_y.asc\n")
            if manifest.slope_component_scale != 1.0:
                output.write(f"slope_component_scale={manifest.slope_component_scale:g}\n")
        elif manifest.slope_degrees_path is not None and manifest.aspect_degrees_path is not None:
            output.write("slope_degrees=slope_degrees.asc\n")
            output.write("aspect_degrees=aspect_degrees.asc\n")
        else:
            output.write("derive_slope_from_elevation=true\n")
    return output_path


def stage_raster(path: Path, output_dir: Path, filename: str, target: dict, *, categorical: bool, integer_output: bool) -> None:
    array, nodata, _ = reproject_array(path, target, categorical=categorical)
    write_arc_ascii(
        output_dir / filename,
        array,
        target["transform"],
        float(nodata if nodata is not None else -9999.0),
        integer_output=integer_output,
    )


def prepare(manifest: GeoTiffSourceManifest, output_dir: Path) -> dict:
    ensure_output_dir_ready(output_dir)
    target = open_target_profile(manifest.target_grid_path)

    shutil.copyfile(manifest.fuel_mapping_csv_path, output_dir / "fuel_mapping.csv")
    stage_raster(manifest.vegetation_id_path, output_dir, "vegetation_id.asc", target, categorical=True, integer_output=True)
    stage_raster(manifest.elevation_m_path, output_dir, "elevation_m.asc", target, categorical=False, integer_output=False)
    stage_raster(manifest.canopy_cover_path, output_dir, "canopy_cover.asc", target, categorical=False, integer_output=False)
    stage_raster(manifest.canopy_base_height_m_path, output_dir, "canopy_base_height_m.asc", target, categorical=False, integer_output=False)
    stage_raster(manifest.canopy_bulk_density_path, output_dir, "canopy_bulk_density.asc", target, categorical=False, integer_output=False)

    if manifest.burnable_mask_path is not None:
        stage_raster(manifest.burnable_mask_path, output_dir, "burnable_mask.asc", target, categorical=True, integer_output=True)
    if manifest.slope_x_path is not None:
        stage_raster(manifest.slope_x_path, output_dir, "slope_x.asc", target, categorical=False, integer_output=False)
    if manifest.slope_y_path is not None:
        stage_raster(manifest.slope_y_path, output_dir, "slope_y.asc", target, categorical=False, integer_output=False)
    if manifest.slope_degrees_path is not None:
        stage_raster(manifest.slope_degrees_path, output_dir, "slope_degrees.asc", target, categorical=False, integer_output=False)
    if manifest.aspect_degrees_path is not None:
        stage_raster(manifest.aspect_degrees_path, output_dir, "aspect_degrees.asc", target, categorical=False, integer_output=False)

    aligned_manifest = write_vegetation_source_manifest(manifest, output_dir)
    return {
        "aligned_manifest": aligned_manifest,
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
        "GEOTIFF_SOURCE_READY"
        f" source_manifest={manifest.manifest_path}"
        f" aligned_manifest={result['aligned_manifest']}"
        f" width={result['width']}"
        f" height={result['height']}"
        f" cell_size_m={result['cell_size_m']:g}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
