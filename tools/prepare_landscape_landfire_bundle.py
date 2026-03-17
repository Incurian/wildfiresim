from __future__ import annotations

import argparse
import os
import re
import zipfile
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, Dict, Iterable, Optional


RASTER_SUFFIXES = {".tif", ".tiff"}


@dataclass
class BundleDiscoveryResult:
    bundle_input_path: Path
    bundle_root_path: Path
    extracted_bundle_path: Optional[Path]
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
    slope_mode: str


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


def iter_raster_files(root: Path) -> Iterable[Path]:
    for path in sorted(root.rglob("*")):
        if path.is_file() and path.suffix.lower() in RASTER_SUFFIXES:
            yield path.resolve()


def filename_tokens(path: Path) -> set[str]:
    stem = path.stem.lower()
    return {token for token in re.split(r"[^a-z0-9]+", stem) if token}


def stem_contains(path: Path, needle: str) -> bool:
    return needle in path.stem.lower()


def matches_fuel(path: Path) -> bool:
    tokens = filename_tokens(path)
    return "fbfm40" in tokens or stem_contains(path, "fbfm40") or {"fuel", "model"} <= tokens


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


def discover_single(
    raster_paths: list[Path],
    role_name: str,
    matcher: Callable[[Path], bool],
    *,
    required: bool,
) -> Optional[Path]:
    matches = [path for path in raster_paths if matcher(path)]
    if not matches:
        if required:
            raise RuntimeError(f"failed to autodiscover required LANDFIRE bundle layer: {role_name}")
        return None
    if len(matches) > 1:
        preview = ", ".join(path.name for path in matches[:6])
        raise RuntimeError(f"autodiscovery found multiple candidates for {role_name}: {preview}")
    return matches[0]


def discover_bundle(bundle_path: Path, output_dir: Path) -> BundleDiscoveryResult:
    bundle_root_path, extracted_bundle_path = resolve_bundle_root(bundle_path, output_dir)
    raster_paths = list(iter_raster_files(bundle_root_path))
    if not raster_paths:
        raise RuntimeError(f"no raster files were found under bundle input: {bundle_path}")

    # Bundle autodiscovery is filename-heuristic only; fail on ambiguity instead of guessing.
    fuel_model_id_path = discover_single(raster_paths, "fuel_model_id", matches_fuel, required=True)
    elevation_m_path = discover_single(raster_paths, "elevation_m", matches_elevation, required=True)
    canopy_cover_pct_path = discover_single(raster_paths, "canopy_cover_pct", matches_canopy_cover, required=True)
    canopy_base_height_dm_path = discover_single(raster_paths, "canopy_base_height_dm", matches_cbh, required=True)
    canopy_bulk_density_gpm3_path = discover_single(raster_paths, "canopy_bulk_density_gpm3", matches_cbd, required=True)
    burnable_mask_path = discover_single(raster_paths, "burnable_mask", matches_burnable_mask, required=False)

    slope_x_permille_path = discover_single(raster_paths, "slope_x_permille", matches_slope_x, required=False)
    slope_y_permille_path = discover_single(raster_paths, "slope_y_permille", matches_slope_y, required=False)
    slope_degrees_path = discover_single(raster_paths, "slope_degrees", matches_slope_degrees, required=False)
    aspect_degrees_path = discover_single(raster_paths, "aspect_degrees", matches_aspect, required=False)

    if slope_x_permille_path is not None or slope_y_permille_path is not None:
        if slope_x_permille_path is None or slope_y_permille_path is None:
            raise RuntimeError("bundle autodiscovery found only one direct slope component; both slope_x_permille and slope_y_permille are required")
        slope_mode = "direct_components"
        derive_slope_from_elevation = False
        slope_degrees_path = None
        aspect_degrees_path = None
    elif slope_degrees_path is not None or aspect_degrees_path is not None:
        if slope_degrees_path is None or aspect_degrees_path is None:
            raise RuntimeError("bundle autodiscovery found only one slope/aspect layer; both slope_degrees and aspect_degrees are required")
        slope_mode = "slope_aspect"
        derive_slope_from_elevation = False
    else:
        slope_mode = "derive_from_elevation"
        derive_slope_from_elevation = True

    return BundleDiscoveryResult(
        bundle_input_path=bundle_path.resolve(),
        bundle_root_path=bundle_root_path,
        extracted_bundle_path=extracted_bundle_path,
        fuel_model_id_path=fuel_model_id_path,
        elevation_m_path=elevation_m_path,
        canopy_cover_pct_path=canopy_cover_pct_path,
        canopy_base_height_dm_path=canopy_base_height_dm_path,
        canopy_bulk_density_gpm3_path=canopy_bulk_density_gpm3_path,
        burnable_mask_path=burnable_mask_path,
        slope_x_permille_path=slope_x_permille_path,
        slope_y_permille_path=slope_y_permille_path,
        slope_degrees_path=slope_degrees_path,
        aspect_degrees_path=aspect_degrees_path,
        derive_slope_from_elevation=derive_slope_from_elevation,
        slope_mode=slope_mode,
    )


def relative_path(from_dir: Path, target_path: Path) -> str:
    return os.path.relpath(target_path, start=from_dir)


def write_landfire_manifest(output_path: Path, discovery: BundleDiscoveryResult) -> None:
    output_dir = output_path.parent
    with output_path.open("w", newline="") as output:
        output.write("format=wf_landfire_landscape_source_v1\n")
        output.write(f"target_grid={relative_path(output_dir, discovery.fuel_model_id_path)}\n")
        output.write(f"fuel_model_id={relative_path(output_dir, discovery.fuel_model_id_path)}\n")
        output.write(f"elevation_m={relative_path(output_dir, discovery.elevation_m_path)}\n")
        output.write(f"canopy_cover_pct={relative_path(output_dir, discovery.canopy_cover_pct_path)}\n")
        output.write(f"canopy_base_height_dm={relative_path(output_dir, discovery.canopy_base_height_dm_path)}\n")
        output.write(f"canopy_bulk_density_gpm3={relative_path(output_dir, discovery.canopy_bulk_density_gpm3_path)}\n")
        if discovery.burnable_mask_path is not None:
            output.write(f"burnable_mask={relative_path(output_dir, discovery.burnable_mask_path)}\n")
        if discovery.slope_x_permille_path is not None and discovery.slope_y_permille_path is not None:
            output.write(f"slope_x_permille={relative_path(output_dir, discovery.slope_x_permille_path)}\n")
            output.write(f"slope_y_permille={relative_path(output_dir, discovery.slope_y_permille_path)}\n")
        elif discovery.slope_degrees_path is not None and discovery.aspect_degrees_path is not None:
            output.write(f"slope_degrees={relative_path(output_dir, discovery.slope_degrees_path)}\n")
            output.write(f"aspect_degrees={relative_path(output_dir, discovery.aspect_degrees_path)}\n")
        else:
            output.write("derive_slope_from_elevation=true\n")
        output.write("fuel_model_id_nodata=99\n")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--bundle-path", required=True)
    parser.add_argument("--output-dir", required=True)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    bundle_path = Path(args.bundle_path).resolve()
    output_dir = Path(args.output_dir).resolve()
    ensure_output_dir_ready(output_dir)

    discovery = discover_bundle(bundle_path, output_dir)
    manifest_path = output_dir / "landfire_source.manifest"
    write_landfire_manifest(manifest_path, discovery)

    discovered_layers = 5
    discovered_layers += 1 if discovery.burnable_mask_path is not None else 0
    if discovery.slope_mode == "direct_components":
        discovered_layers += 2
    elif discovery.slope_mode == "slope_aspect":
        discovered_layers += 2

    print(
        "LANDFIRE_BUNDLE_READY"
        f" bundle_path={discovery.bundle_input_path}"
        f" bundle_root={discovery.bundle_root_path}"
        f" landfire_manifest={manifest_path}"
        f" slope_mode={discovery.slope_mode}"
        f" discovered_layers={discovered_layers}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
