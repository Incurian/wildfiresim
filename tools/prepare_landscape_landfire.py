from __future__ import annotations

import argparse
import csv
from dataclasses import dataclass
from pathlib import Path
from typing import Dict, Optional

try:
    import numpy
    import rasterio
except ImportError as exc:  # pragma: no cover - managed smoke path covers the real import.
    raise SystemExit(
        "rasterio is not available. Run scripts/install_gis_deps.ps1 first."
    ) from exc


NONBURNABLE_FUEL_IDS = {0, 91, 92, 93, 98, 99}


@dataclass
class LandfireSourceManifest:
    manifest_path: Path
    target_grid_path: Path
    fuel_model_id_path: Path
    elevation_m_path: Path
    canopy_cover_pct_path: Path
    canopy_base_height_dm_path: Path
    canopy_bulk_density_gpm3_path: Path
    burnable_mask_path: Optional[Path]
    slope_x_permille_path: Optional[Path]
    slope_y_permille_path: Optional[Path]
    slope_degrees_path: Optional[Path]
    aspect_degrees_path: Optional[Path]
    derive_slope_from_elevation: bool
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


def ensure_output_dir_ready(path: Path) -> None:
    if path.exists():
        if not path.is_dir():
            raise RuntimeError(f"output path is not a directory: {path}")
        if any(path.iterdir()):
            raise RuntimeError(f"output directory must be empty: {path}")
    else:
        path.mkdir(parents=True, exist_ok=True)


def load_manifest(manifest_path: Path) -> LandfireSourceManifest:
    entries = parse_key_value_file(manifest_path)
    if entries.get("format", "").lower() != "wf_landfire_landscape_source_v1":
        raise RuntimeError("LANDFIRE source manifest format must be wf_landfire_landscape_source_v1")

    base_dir = manifest_path.parent

    def require_path(key: str) -> Path:
        if key not in entries:
            raise RuntimeError(f"missing required LANDFIRE source manifest key: {key}")
        return resolve_path(base_dir, entries[key])

    fuel_model_id_path = require_path("fuel_model_id")
    target_grid_path = resolve_path(base_dir, entries["target_grid"]) if "target_grid" in entries else fuel_model_id_path
    burnable_mask_path = resolve_path(base_dir, entries["burnable_mask"]) if "burnable_mask" in entries else None
    slope_x_permille_path = resolve_path(base_dir, entries["slope_x_permille"]) if "slope_x_permille" in entries else None
    slope_y_permille_path = resolve_path(base_dir, entries["slope_y_permille"]) if "slope_y_permille" in entries else None
    slope_degrees_path = resolve_path(base_dir, entries["slope_degrees"]) if "slope_degrees" in entries else None
    aspect_degrees_path = resolve_path(base_dir, entries["aspect_degrees"]) if "aspect_degrees" in entries else None
    derive_slope_from_elevation = parse_bool(entries.get("derive_slope_from_elevation", "false"))

    has_direct = slope_x_permille_path is not None or slope_y_permille_path is not None
    has_aspect = slope_degrees_path is not None or aspect_degrees_path is not None
    slope_mode_count = int(has_direct) + int(has_aspect) + int(derive_slope_from_elevation)
    if slope_mode_count != 1:
        raise RuntimeError("LANDFIRE source manifest must specify exactly one slope mode")
    if has_direct and (slope_x_permille_path is None or slope_y_permille_path is None):
        raise RuntimeError("direct slope mode requires both slope_x_permille and slope_y_permille")
    if has_aspect and (slope_degrees_path is None or aspect_degrees_path is None):
        raise RuntimeError("slope/aspect mode requires both slope_degrees and aspect_degrees")

    fuel_model_id_nodata = int(entries.get("fuel_model_id_nodata", "99"))
    if fuel_model_id_nodata not in NONBURNABLE_FUEL_IDS:
        raise RuntimeError(
            "fuel_model_id_nodata must be one of the supported nonburnable IDs: 0, 91, 92, 93, 98, 99"
        )

    return LandfireSourceManifest(
        manifest_path=manifest_path,
        target_grid_path=target_grid_path,
        fuel_model_id_path=fuel_model_id_path,
        elevation_m_path=require_path("elevation_m"),
        canopy_cover_pct_path=require_path("canopy_cover_pct"),
        canopy_base_height_dm_path=require_path("canopy_base_height_dm"),
        canopy_bulk_density_gpm3_path=require_path("canopy_bulk_density_gpm3"),
        burnable_mask_path=burnable_mask_path,
        slope_x_permille_path=slope_x_permille_path,
        slope_y_permille_path=slope_y_permille_path,
        slope_degrees_path=slope_degrees_path,
        aspect_degrees_path=aspect_degrees_path,
        derive_slope_from_elevation=derive_slope_from_elevation,
        fuel_model_id_nodata=fuel_model_id_nodata,
    )


def load_supported_fuel_ids() -> set[int]:
    csv_path = Path(__file__).resolve().parents[1] / "data" / "fuel" / "scott_burgan_40_verified.csv"
    with csv_path.open(newline="") as handle:
        reader = csv.DictReader(handle)
        supported_ids = {0}
        for row in reader:
            supported_ids.add(int(row["id"]))
    return supported_ids


def collect_identity_mapping_ids(path: Path) -> list[int]:
    with rasterio.open(path) as dataset:
        values = dataset.read(1).reshape(-1)
        if dataset.nodata is not None:
            mask = numpy.isclose(values.astype("float64"), float(dataset.nodata))
            values = values[~mask]

    ids: set[int] = set()
    for raw_value in values.tolist():
        value = float(raw_value)
        rounded = int(round(value))
        if abs(value - rounded) > 1.0e-6:
            raise RuntimeError(f"fuel_model_id raster contains non-integer value: {value:g}")
        if rounded < 0 or rounded > 65535:
            raise RuntimeError(f"fuel_model_id raster contains out-of-range value: {rounded}")
        ids.add(rounded)

    if not ids:
        raise RuntimeError(f"fuel_model_id raster contains no non-nodata cells: {path}")

    supported_ids = load_supported_fuel_ids()
    unsupported_ids = sorted(value for value in ids if value not in supported_ids)
    if unsupported_ids:
        preview = ", ".join(str(value) for value in unsupported_ids[:8])
        raise RuntimeError(
            "fuel_model_id raster contains IDs outside the checked-in Scott/Burgan catalog or supported alias set: "
            + preview
        )

    return sorted(ids)


def write_identity_mapping_csv(path: Path, fuel_ids: list[int]) -> None:
    with path.open("w", newline="") as output:
        output.write("source_id,fuel_model_id\n")
        for fuel_id in fuel_ids:
            output.write(f"{fuel_id},{fuel_id}\n")


def write_geotiff_manifest(path: Path, manifest: LandfireSourceManifest, mapping_csv_path: Path) -> None:
    with path.open("w", newline="") as output:
        output.write("format=wf_geotiff_landscape_source_v1\n")
        output.write(f"target_grid={manifest.target_grid_path}\n")
        output.write(f"vegetation_id={manifest.fuel_model_id_path}\n")
        output.write(f"fuel_mapping_csv={mapping_csv_path.name}\n")
        output.write(f"elevation_m={manifest.elevation_m_path}\n")
        output.write(f"canopy_cover={manifest.canopy_cover_pct_path}\n")
        output.write("canopy_cover_scale=0.01\n")
        output.write(f"canopy_base_height_m={manifest.canopy_base_height_dm_path}\n")
        output.write("canopy_base_height_scale=0.1\n")
        output.write(f"canopy_bulk_density={manifest.canopy_bulk_density_gpm3_path}\n")
        output.write("canopy_bulk_density_scale=0.001\n")
        output.write(f"fuel_model_id_nodata={manifest.fuel_model_id_nodata}\n")
        if manifest.burnable_mask_path is not None:
            output.write(f"burnable_mask={manifest.burnable_mask_path}\n")
        if manifest.slope_x_permille_path is not None and manifest.slope_y_permille_path is not None:
            output.write(f"slope_x={manifest.slope_x_permille_path}\n")
            output.write(f"slope_y={manifest.slope_y_permille_path}\n")
            output.write("slope_component_scale=0.001\n")
        elif manifest.slope_degrees_path is not None and manifest.aspect_degrees_path is not None:
            output.write(f"slope_degrees={manifest.slope_degrees_path}\n")
            output.write(f"aspect_degrees={manifest.aspect_degrees_path}\n")
        else:
            output.write("derive_slope_from_elevation=true\n")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-manifest", required=True)
    parser.add_argument("--output-dir", required=True)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    manifest = load_manifest(Path(args.source_manifest).resolve())
    output_dir = Path(args.output_dir).resolve()
    ensure_output_dir_ready(output_dir)

    fuel_ids = collect_identity_mapping_ids(manifest.fuel_model_id_path)
    mapping_csv_path = output_dir / "fuel_model_identity_mapping.csv"
    geotiff_manifest_path = output_dir / "geotiff_source.manifest"

    write_identity_mapping_csv(mapping_csv_path, fuel_ids)
    write_geotiff_manifest(geotiff_manifest_path, manifest, mapping_csv_path)

    print(
        "LANDFIRE_SOURCE_READY"
        f" source_manifest={manifest.manifest_path}"
        f" geotiff_manifest={geotiff_manifest_path}"
        f" mapping_csv={mapping_csv_path}"
        f" fuel_ids={len(fuel_ids)}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
