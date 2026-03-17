from __future__ import annotations

import argparse
import csv
import os
import re
import shutil
import zipfile
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, Iterable, Optional

try:
    import numpy
    import rasterio
except ImportError as exc:  # pragma: no cover - smoke path covers the real import.
    raise SystemExit(
        "rasterio is not available. Run scripts/install_gis_deps.ps1 first."
    ) from exc


RASTER_SUFFIXES = {".tif", ".tiff"}
CSV_SUFFIXES = {".csv"}
NONBURNABLE_FUEL_IDS = {0, 91, 92, 93, 98, 99}


@dataclass
class BundleDiscoveryResult:
    bundle_input_path: Path
    bundle_root_path: Path
    extracted_bundle_path: Optional[Path]
    categorical_source_path: Path
    target_grid_path: Path
    mapping_csv_source_path: Optional[Path]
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
    mapping_mode: str
    category_ids: list[int]


def ensure_output_dir_ready(path: Path) -> None:
    if path.exists():
        if not path.is_dir():
            raise RuntimeError(f"output path is not a directory: {path}")
        if any(path.iterdir()):
            raise RuntimeError(f"output directory must be empty: {path}")
    else:
        path.mkdir(parents=True, exist_ok=True)


def resolve_bundle_root(bundle_path: Path, output_dir: Path) -> tuple[Path, Optional[Path]]:
    if bundle_path.is_dir():
        return bundle_path.resolve(), None
    if bundle_path.is_file() and bundle_path.suffix.lower() == ".zip":
        extracted_dir = output_dir / "bundle"
        extracted_dir.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(bundle_path) as archive:
            archive.extractall(extracted_dir)
        return extracted_dir.resolve(), extracted_dir.resolve()
    raise RuntimeError("bundle_path must point to a local directory or .zip archive")


def iter_paths(root: Path, suffixes: set[str]) -> Iterable[Path]:
    for path in sorted(root.rglob("*")):
        if path.is_file() and path.suffix.lower() in suffixes:
            yield path.resolve()


def filename_tokens(path: Path) -> set[str]:
    stem = path.stem.lower()
    return {token for token in re.split(r"[^a-z0-9]+", stem) if token}


def stem_contains(path: Path, needle: str) -> bool:
    return needle in path.stem.lower()


def matches_categorical_source(path: Path) -> bool:
    tokens = filename_tokens(path)
    if "fbfm40" in tokens or stem_contains(path, "fbfm40"):
        return True
    if {"fuel", "model"} <= tokens or {"fuel", "model", "id"} <= tokens:
        return True
    if stem_contains(path, "fuel_model") or stem_contains(path, "fuelmodel"):
        return True
    if {"vegetation", "id"} <= tokens or "vegetation" in tokens or "veg" in tokens:
        return True
    if {"land", "cover"} <= tokens or "landcover" in tokens or "land_cover" in path.stem.lower():
        return True
    return False


def matches_elevation(path: Path) -> bool:
    tokens = filename_tokens(path)
    return "elev" in tokens or "elevation" in tokens or "dem" in tokens


def matches_canopy_cover(path: Path) -> bool:
    tokens = filename_tokens(path)
    return "cc" in tokens or {"canopy", "cover"} <= tokens


def matches_cbh(path: Path) -> bool:
    tokens = filename_tokens(path)
    return "cbh" in tokens or {"canopy", "base", "height"} <= tokens


def matches_cbd(path: Path) -> bool:
    tokens = filename_tokens(path)
    return "cbd" in tokens or {"canopy", "bulk", "density"} <= tokens


def matches_burnable_mask(path: Path) -> bool:
    tokens = filename_tokens(path)
    return "burnable" in tokens or {"burnable", "mask"} <= tokens or "mask" in tokens


def matches_slope_x(path: Path) -> bool:
    tokens = filename_tokens(path)
    return "slpx" in tokens or {"slope", "x"} <= tokens or stem_contains(path, "slpx") or stem_contains(path, "slopex")


def matches_slope_y(path: Path) -> bool:
    tokens = filename_tokens(path)
    return "slpy" in tokens or {"slope", "y"} <= tokens or stem_contains(path, "slpy") or stem_contains(path, "slopey")


def matches_slope_degrees(path: Path) -> bool:
    tokens = filename_tokens(path)
    if matches_slope_x(path) or matches_slope_y(path):
        return False
    return "slope" in tokens or stem_contains(path, "slope")


def matches_aspect(path: Path) -> bool:
    tokens = filename_tokens(path)
    return "aspect" in tokens or stem_contains(path, "aspect")


def matches_mapping_csv(path: Path) -> bool:
    tokens = filename_tokens(path)
    stem = path.stem.lower()
    if "mapping" in tokens:
        return True
    if {"fuel", "mapping"} <= tokens or {"vegetation", "fuel"} <= tokens:
        return True
    return "mapping" in stem or "vegetation_to_fuel" in stem or "fuel_mapping" in stem


def discover_single(
    candidates: list[Path],
    role_name: str,
    matcher: Callable[[Path], bool],
    *,
    required: bool,
) -> Optional[Path]:
    matches = [path for path in candidates if matcher(path)]
    if not matches:
        if required:
            raise RuntimeError(f"failed to autodiscover required custom landscape bundle layer: {role_name}")
        return None
    if len(matches) > 1:
        preview = ", ".join(path.name for path in matches[:6])
        raise RuntimeError(f"autodiscovery found multiple candidates for {role_name}: {preview}")
    return matches[0]


def infer_cover_scale(path: Path, explicit_scale: Optional[float]) -> float:
    if explicit_scale is not None:
        return explicit_scale
    tokens = filename_tokens(path)
    if "pct" in tokens or "percent" in tokens or stem_contains(path, "pct"):
        return 0.01
    return 1.0


def infer_cbh_scale(path: Path, explicit_scale: Optional[float]) -> float:
    if explicit_scale is not None:
        return explicit_scale
    tokens = filename_tokens(path)
    if "dm" in tokens or "decimeter" in tokens or stem_contains(path, "dm"):
        return 0.1
    return 1.0


def infer_cbd_scale(path: Path, explicit_scale: Optional[float]) -> float:
    if explicit_scale is not None:
        return explicit_scale
    tokens = filename_tokens(path)
    if "gpm3" in tokens or stem_contains(path, "gpm3"):
        return 0.001
    return 1.0


def infer_slope_component_scale(
    slope_x_path: Optional[Path],
    slope_y_path: Optional[Path],
    explicit_scale: Optional[float],
) -> float:
    if explicit_scale is not None:
        return explicit_scale
    for path in (slope_x_path, slope_y_path):
        if path is None:
            continue
        tokens = filename_tokens(path)
        if "permille" in tokens or stem_contains(path, "permille"):
            return 0.001
    return 1.0


def load_supported_fuel_ids() -> set[int]:
    csv_path = Path(__file__).resolve().parents[1] / "data" / "fuel" / "scott_burgan_40_verified.csv"
    with csv_path.open(newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle)
        supported_ids = set(NONBURNABLE_FUEL_IDS)
        for row in reader:
            supported_ids.add(int(row["id"]))
    return supported_ids


def collect_category_ids(path: Path) -> list[int]:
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
            raise RuntimeError(f"categorical fuel source raster contains non-integer value: {value:g}")
        if rounded < 0 or rounded > 65535:
            raise RuntimeError(f"categorical fuel source raster contains out-of-range value: {rounded}")
        ids.add(rounded)

    if not ids:
        raise RuntimeError(f"categorical fuel source raster contains no non-nodata cells: {path}")

    return sorted(ids)


def discover_bundle(
    bundle_path: Path,
    output_dir: Path,
    *,
    explicit_mapping_csv_path: Optional[Path],
    explicit_target_grid_path: Optional[Path],
    fuel_model_id_nodata: int,
    canopy_cover_scale: Optional[float],
    canopy_base_height_scale: Optional[float],
    canopy_bulk_density_scale: Optional[float],
    slope_component_scale: Optional[float],
) -> BundleDiscoveryResult:
    bundle_root_path, extracted_bundle_path = resolve_bundle_root(bundle_path, output_dir)
    raster_paths = list(iter_paths(bundle_root_path, RASTER_SUFFIXES))
    if not raster_paths:
        raise RuntimeError(f"no raster files were found under bundle input: {bundle_path}")

    csv_paths = list(iter_paths(bundle_root_path, CSV_SUFFIXES))

    categorical_source_path = discover_single(raster_paths, "categorical_fuel_source", matches_categorical_source, required=True)
    elevation_m_path = discover_single(raster_paths, "elevation_m", matches_elevation, required=True)
    canopy_cover_path = discover_single(raster_paths, "canopy_cover", matches_canopy_cover, required=True)
    canopy_base_height_m_path = discover_single(raster_paths, "canopy_base_height_m", matches_cbh, required=True)
    canopy_bulk_density_path = discover_single(raster_paths, "canopy_bulk_density", matches_cbd, required=True)
    burnable_mask_path = discover_single(raster_paths, "burnable_mask", matches_burnable_mask, required=False)

    slope_x_path = discover_single(raster_paths, "slope_x", matches_slope_x, required=False)
    slope_y_path = discover_single(raster_paths, "slope_y", matches_slope_y, required=False)
    slope_degrees_path = discover_single(raster_paths, "slope_degrees", matches_slope_degrees, required=False)
    aspect_degrees_path = discover_single(raster_paths, "aspect_degrees", matches_aspect, required=False)

    if slope_x_path is not None or slope_y_path is not None:
        if slope_x_path is None or slope_y_path is None:
            raise RuntimeError("bundle autodiscovery found only one direct slope component; both slope_x and slope_y are required")
        derive_slope_from_elevation = False
        slope_degrees_path = None
        aspect_degrees_path = None
    elif slope_degrees_path is not None or aspect_degrees_path is not None:
        if slope_degrees_path is None or aspect_degrees_path is None:
            raise RuntimeError("bundle autodiscovery found only one slope/aspect layer; both slope_degrees and aspect_degrees are required")
        derive_slope_from_elevation = False
    else:
        derive_slope_from_elevation = True

    category_ids = collect_category_ids(categorical_source_path)

    mapping_csv_source_path = explicit_mapping_csv_path
    if mapping_csv_source_path is None:
        mapping_csv_source_path = discover_single(csv_paths, "fuel_mapping_csv", matches_mapping_csv, required=False)

    mapping_mode = "explicit"
    if mapping_csv_source_path is None:
        supported_ids = load_supported_fuel_ids()
        unsupported_ids = sorted(value for value in category_ids if value not in supported_ids)
        if unsupported_ids:
            preview = ", ".join(str(value) for value in unsupported_ids[:8])
            raise RuntimeError(
                "custom landscape bundle did not discover a mapping csv, and the categorical raster contains IDs "
                "outside the checked-in Scott/Burgan catalog or supported nonburnable set: " + preview
            )
        mapping_mode = "identity"

    target_grid_path = explicit_target_grid_path if explicit_target_grid_path is not None else categorical_source_path

    return BundleDiscoveryResult(
        bundle_input_path=bundle_path.resolve(),
        bundle_root_path=bundle_root_path,
        extracted_bundle_path=extracted_bundle_path,
        categorical_source_path=categorical_source_path,
        target_grid_path=target_grid_path.resolve(),
        mapping_csv_source_path=mapping_csv_source_path.resolve() if mapping_csv_source_path is not None else None,
        elevation_m_path=elevation_m_path,
        canopy_cover_path=canopy_cover_path,
        canopy_base_height_m_path=canopy_base_height_m_path,
        canopy_bulk_density_path=canopy_bulk_density_path,
        burnable_mask_path=burnable_mask_path,
        slope_x_path=slope_x_path,
        slope_y_path=slope_y_path,
        slope_degrees_path=slope_degrees_path,
        aspect_degrees_path=aspect_degrees_path,
        derive_slope_from_elevation=derive_slope_from_elevation,
        canopy_cover_scale=infer_cover_scale(canopy_cover_path, canopy_cover_scale),
        canopy_base_height_scale=infer_cbh_scale(canopy_base_height_m_path, canopy_base_height_scale),
        canopy_bulk_density_scale=infer_cbd_scale(canopy_bulk_density_path, canopy_bulk_density_scale),
        slope_component_scale=infer_slope_component_scale(slope_x_path, slope_y_path, slope_component_scale),
        fuel_model_id_nodata=fuel_model_id_nodata,
        mapping_mode=mapping_mode,
        category_ids=category_ids,
    )


def relative_path(from_dir: Path, target_path: Path) -> str:
    return os.path.relpath(target_path, start=from_dir)


def write_identity_mapping_csv(path: Path, category_ids: list[int]) -> None:
    with path.open("w", newline="", encoding="utf-8") as output:
        output.write("source_id,fuel_model_id\n")
        for category_id in category_ids:
            output.write(f"{category_id},{category_id}\n")


def write_geotiff_manifest(output_path: Path, discovery: BundleDiscoveryResult, mapping_csv_path: Path) -> None:
    output_dir = output_path.parent
    with output_path.open("w", newline="", encoding="utf-8") as output:
        output.write("format=wf_geotiff_landscape_source_v1\n")
        output.write(f"target_grid={relative_path(output_dir, discovery.target_grid_path)}\n")
        output.write(f"vegetation_id={relative_path(output_dir, discovery.categorical_source_path)}\n")
        output.write(f"fuel_mapping_csv={mapping_csv_path.name}\n")
        output.write(f"elevation_m={relative_path(output_dir, discovery.elevation_m_path)}\n")
        output.write(f"canopy_cover={relative_path(output_dir, discovery.canopy_cover_path)}\n")
        if discovery.canopy_cover_scale != 1.0:
            output.write(f"canopy_cover_scale={discovery.canopy_cover_scale:g}\n")
        output.write(f"canopy_base_height_m={relative_path(output_dir, discovery.canopy_base_height_m_path)}\n")
        if discovery.canopy_base_height_scale != 1.0:
            output.write(f"canopy_base_height_scale={discovery.canopy_base_height_scale:g}\n")
        output.write(f"canopy_bulk_density={relative_path(output_dir, discovery.canopy_bulk_density_path)}\n")
        if discovery.canopy_bulk_density_scale != 1.0:
            output.write(f"canopy_bulk_density_scale={discovery.canopy_bulk_density_scale:g}\n")
        output.write(f"fuel_model_id_nodata={discovery.fuel_model_id_nodata}\n")
        if discovery.burnable_mask_path is not None:
            output.write(f"burnable_mask={relative_path(output_dir, discovery.burnable_mask_path)}\n")
        if discovery.slope_x_path is not None and discovery.slope_y_path is not None:
            output.write(f"slope_x={relative_path(output_dir, discovery.slope_x_path)}\n")
            output.write(f"slope_y={relative_path(output_dir, discovery.slope_y_path)}\n")
            if discovery.slope_component_scale != 1.0:
                output.write(f"slope_component_scale={discovery.slope_component_scale:g}\n")
        elif discovery.slope_degrees_path is not None and discovery.aspect_degrees_path is not None:
            output.write(f"slope_degrees={relative_path(output_dir, discovery.slope_degrees_path)}\n")
            output.write(f"aspect_degrees={relative_path(output_dir, discovery.aspect_degrees_path)}\n")
        else:
            output.write("derive_slope_from_elevation=true\n")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--bundle-path", required=True)
    parser.add_argument("--output-dir", required=True)
    parser.add_argument("--fuel-mapping-csv", default="")
    parser.add_argument("--target-grid", default="")
    parser.add_argument("--fuel-model-id-nodata", type=int, default=99)
    parser.add_argument("--canopy-cover-scale", type=float, default=None)
    parser.add_argument("--canopy-base-height-scale", type=float, default=None)
    parser.add_argument("--canopy-bulk-density-scale", type=float, default=None)
    parser.add_argument("--slope-component-scale", type=float, default=None)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    output_dir = Path(args.output_dir).resolve()
    ensure_output_dir_ready(output_dir)

    explicit_mapping_csv_path = Path(args.fuel_mapping_csv).resolve() if args.fuel_mapping_csv else None
    explicit_target_grid_path = Path(args.target_grid).resolve() if args.target_grid else None
    bundle_path = Path(args.bundle_path).resolve()

    discovery = discover_bundle(
        bundle_path,
        output_dir,
        explicit_mapping_csv_path=explicit_mapping_csv_path,
        explicit_target_grid_path=explicit_target_grid_path,
        fuel_model_id_nodata=args.fuel_model_id_nodata,
        canopy_cover_scale=args.canopy_cover_scale,
        canopy_base_height_scale=args.canopy_base_height_scale,
        canopy_bulk_density_scale=args.canopy_bulk_density_scale,
        slope_component_scale=args.slope_component_scale,
    )

    mapping_csv_path = output_dir / "fuel_mapping.csv"
    if discovery.mapping_csv_source_path is not None:
        shutil.copyfile(discovery.mapping_csv_source_path, mapping_csv_path)
    else:
        write_identity_mapping_csv(mapping_csv_path, discovery.category_ids)

    generated_manifest_path = output_dir / "geotiff_source.manifest"
    write_geotiff_manifest(generated_manifest_path, discovery, mapping_csv_path)

    print(
        "CUSTOM_LANDSCAPE_BUNDLE_READY"
        f" bundle_path={discovery.bundle_input_path}"
        f" generated_manifest={generated_manifest_path}"
        f" mapping_csv={mapping_csv_path}"
        f" mapping_mode={discovery.mapping_mode}"
        f" category_ids={len(discovery.category_ids)}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
