from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import time
import urllib.error
import urllib.parse
import urllib.request
import zipfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Dict, Iterable, Optional

try:
    import numpy
    import rasterio
except ImportError as exc:  # pragma: no cover - managed smoke path covers the real import.
    raise SystemExit(
        "rasterio is not available. Run scripts/install_gis_deps.ps1 first."
    ) from exc


ZIP_URL_PATTERN = re.compile(r"https?://[^\s\"']+?\.zip(?:\?[^\s\"']*)?", re.IGNORECASE)
RASTER_SUFFIXES = {".tif", ".tiff"}


@dataclass(frozen=True)
class LayerRequest:
    role_name: str
    layer_code: str
    output_filename: str


@dataclass
class LandfireLfpsSourceManifest:
    manifest_path: Path
    api_base_url: str
    email: str
    area_of_interest: str
    area_of_interest_coordinate_system: str
    output_projection: Optional[str]
    output_resolution: Optional[str]
    resample_method: Optional[str]
    elevation_layer: str
    slope_degrees_layer: str
    aspect_degrees_layer: str
    fuel_model_id_layer: str
    canopy_cover_pct_layer: str
    canopy_base_height_dm_layer: str
    canopy_bulk_density_gpm3_layer: str
    burnable_mask_layer: Optional[str]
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


def ensure_output_dir_ready(path: Path) -> None:
    if path.exists():
        if not path.is_dir():
            raise RuntimeError(f"output path is not a directory: {path}")
        if any(path.iterdir()):
            raise RuntimeError(f"output directory must be empty: {path}")
    else:
        path.mkdir(parents=True, exist_ok=True)


def load_manifest(manifest_path: Path) -> LandfireLfpsSourceManifest:
    entries = parse_key_value_file(manifest_path)
    if entries.get("format", "").lower() != "wf_landfire_lfps_source_v1":
        raise RuntimeError("LFPS source manifest format must be wf_landfire_lfps_source_v1")

    def require_value(key: str) -> str:
        if key not in entries:
            raise RuntimeError(f"missing required LFPS source manifest key: {key}")
        return trim(entries[key])

    manifest = LandfireLfpsSourceManifest(
        manifest_path=manifest_path,
        api_base_url=trim(entries.get("api_base_url", "https://lfps.usgs.gov/api")).rstrip("/"),
        email=require_value("email"),
        area_of_interest=require_value("area_of_interest"),
        area_of_interest_coordinate_system=require_value("area_of_interest_coordinate_system"),
        output_projection=trim(entries["output_projection"]) if "output_projection" in entries else None,
        output_resolution=trim(entries["output_resolution"]) if "output_resolution" in entries else None,
        resample_method=trim(entries["resample_method"]) if "resample_method" in entries else None,
        elevation_layer=require_value("elevation_layer"),
        slope_degrees_layer=require_value("slope_degrees_layer"),
        aspect_degrees_layer=require_value("aspect_degrees_layer"),
        fuel_model_id_layer=require_value("fuel_model_id_layer"),
        canopy_cover_pct_layer=require_value("canopy_cover_pct_layer"),
        canopy_base_height_dm_layer=require_value("canopy_base_height_dm_layer"),
        canopy_bulk_density_gpm3_layer=require_value("canopy_bulk_density_gpm3_layer"),
        burnable_mask_layer=trim(entries["burnable_mask_layer"]) if "burnable_mask_layer" in entries else None,
        fuel_model_id_nodata=int(entries.get("fuel_model_id_nodata", "99")),
    )

    layer_codes = [request.layer_code for request in requested_layers(manifest)]
    duplicates = sorted(
        {layer_code for layer_code in layer_codes if layer_codes.count(layer_code) > 1}
    )
    if duplicates:
        preview = ", ".join(duplicates[:6])
        raise RuntimeError(f"LFPS source manifest contains duplicate layer codes: {preview}")

    return manifest


def requested_layers(manifest: LandfireLfpsSourceManifest) -> list[LayerRequest]:
    requests = [
        LayerRequest("elevation_m", manifest.elevation_layer, "elevation_m.tif"),
        LayerRequest("slope_degrees", manifest.slope_degrees_layer, "slope_degrees.tif"),
        LayerRequest("aspect_degrees", manifest.aspect_degrees_layer, "aspect_degrees.tif"),
        LayerRequest("fuel_model_id", manifest.fuel_model_id_layer, "fuel_model_id.tif"),
        LayerRequest("canopy_cover_pct", manifest.canopy_cover_pct_layer, "canopy_cover_pct.tif"),
        LayerRequest("canopy_base_height_dm", manifest.canopy_base_height_dm_layer, "canopy_base_height_dm.tif"),
        LayerRequest("canopy_bulk_density_gpm3", manifest.canopy_bulk_density_gpm3_layer, "canopy_bulk_density_gpm3.tif"),
    ]
    if manifest.burnable_mask_layer is not None:
        requests.append(LayerRequest("burnable_mask", manifest.burnable_mask_layer, "burnable_mask.tif"))
    return requests


def relative_path(from_dir: Path, target_path: Path) -> str:
    return os.path.relpath(target_path, start=from_dir)


def encode_query(params: Dict[str, str]) -> str:
    return "&".join(
        f"{urllib.parse.quote(key, safe='')}={urllib.parse.quote(value, safe='')}"
        for key, value in params.items()
    )


def request_json(url: str) -> Any:
    request = urllib.request.Request(url, headers={"Accept": "application/json", "User-Agent": "wildfiresim-lfs-prep/1"})
    try:
        with urllib.request.urlopen(request, timeout=30.0) as response:
            body = response.read().decode("utf-8")
    except urllib.error.HTTPError as exc:
        error_body = exc.read().decode("utf-8", errors="replace").strip()
        if error_body:
            raise RuntimeError(f"LFPS request failed with HTTP {exc.code}: {error_body}") from exc
        raise RuntimeError(f"LFPS request failed with HTTP {exc.code}") from exc
    except urllib.error.URLError as exc:
        raise RuntimeError(f"LFPS request failed: {exc.reason}") from exc

    try:
        return json.loads(body)
    except json.JSONDecodeError as exc:
        preview = body[:240].replace("\n", " ")
        raise RuntimeError(f"LFPS response was not valid JSON: {preview}") from exc


def flatten_strings(value: Any) -> Iterable[str]:
    if isinstance(value, str):
        yield value
        return
    if isinstance(value, dict):
        for nested in value.values():
            yield from flatten_strings(nested)
        return
    if isinstance(value, list):
        for nested in value:
            yield from flatten_strings(nested)


def normalize_key(value: str) -> str:
    return re.sub(r"[^a-z0-9]+", "", value.lower())


def find_key_values(payload: Any, wanted: set[str]) -> Iterable[Any]:
    if isinstance(payload, dict):
        for key, value in payload.items():
            if normalize_key(key) in wanted:
                yield value
            yield from find_key_values(value, wanted)
    elif isinstance(payload, list):
        for item in payload:
            yield from find_key_values(item, wanted)


def extract_job_id(payload: Any) -> str:
    for value in find_key_values(payload, {"jobid"}):
        if isinstance(value, (str, int)):
            job_id = str(value).strip()
            if job_id:
                return job_id
    raise RuntimeError(f"LFPS submit response did not contain a job ID: {payload}")


def extract_status(payload: Any) -> str:
    for value in find_key_values(payload, {"status", "jobstatus", "state"}):
        if isinstance(value, str):
            status = value.strip()
            if status:
                return status
    return ""


def extract_download_url(payload: Any) -> Optional[str]:
    for value in find_key_values(payload, {"downloadurl", "downloadfileurl", "resulturl", "outputurl", "url"}):
        if isinstance(value, str):
            match = ZIP_URL_PATTERN.search(value)
            if match:
                return match.group(0)
    for text in flatten_strings(payload):
        match = ZIP_URL_PATTERN.search(text)
        if match:
            return match.group(0)
    return None


def extract_messages(payload: Any) -> list[str]:
    messages = []
    for text in flatten_strings(payload):
        compact = " ".join(text.split())
        if compact and compact not in messages:
            messages.append(compact)
    return messages


def build_submit_url(manifest: LandfireLfpsSourceManifest) -> str:
    params = {
        "Email": manifest.email,
        "Area_Of_Interest": manifest.area_of_interest,
        "Area_Of_Interest_Coordinate_System": manifest.area_of_interest_coordinate_system,
        "Layer_List": ";".join(request.layer_code for request in requested_layers(manifest)),
    }
    if manifest.output_projection is not None:
        params["Output_Projection"] = manifest.output_projection
    if manifest.output_resolution is not None:
        params["Output_Resolution"] = manifest.output_resolution
    if manifest.resample_method is not None:
        params["Resample_Method"] = manifest.resample_method
    return f"{manifest.api_base_url}/job/submit?{encode_query(params)}"


def submit_job(manifest: LandfireLfpsSourceManifest) -> str:
    payload = request_json(build_submit_url(manifest))
    return extract_job_id(payload)


def status_url(manifest: LandfireLfpsSourceManifest, job_id: str) -> str:
    return f"{manifest.api_base_url}/job/status?{encode_query({'JobId': job_id})}"


def is_success_status(status: str) -> bool:
    lowered = normalize_key(status)
    return any(token in lowered for token in ("succeed", "success", "complete", "completed", "done"))


def is_failure_status(status: str) -> bool:
    lowered = normalize_key(status)
    return any(token in lowered for token in ("fail", "error", "cancel"))


def wait_for_job_completion(
    manifest: LandfireLfpsSourceManifest,
    job_id: str,
    *,
    timeout_seconds: float,
    poll_interval_seconds: float,
) -> tuple[str, str]:
    deadline = time.monotonic() + timeout_seconds
    last_status = ""

    while True:
        payload = request_json(status_url(manifest, job_id))
        status = extract_status(payload)
        download_url = extract_download_url(payload)

        if download_url is not None:
            return status or "completed", download_url

        if status:
            last_status = status
            if is_success_status(status):
                raise RuntimeError(
                    "LFPS job completed without a downloadable zip URL in the status payload"
                )
            if is_failure_status(status):
                preview = "; ".join(extract_messages(payload)[:4])
                if preview:
                    raise RuntimeError(f"LFPS job {job_id} ended with status {status}: {preview}")
                raise RuntimeError(f"LFPS job {job_id} ended with status {status}")

        if time.monotonic() >= deadline:
            waited = int(round(timeout_seconds))
            raise RuntimeError(
                f"timed out waiting for LFPS job {job_id} after {waited}s; last_status={last_status or 'unknown'}"
            )

        time.sleep(max(1.0, poll_interval_seconds))


def copy_or_download_archive(
    archive_destination: Path,
    *,
    download_archive_path: Optional[Path],
    download_url: Optional[str],
) -> str:
    if download_archive_path is not None:
        shutil.copyfile(download_archive_path, archive_destination)
        return "archive"
    if download_url is None:
        raise RuntimeError("download_url is required when replaying a local archive is not requested")

    request = urllib.request.Request(download_url, headers={"User-Agent": "wildfiresim-lfs-prep/1"})
    try:
        with urllib.request.urlopen(request, timeout=120.0) as response:
            with archive_destination.open("wb") as output:
                shutil.copyfileobj(response, output)
    except urllib.error.HTTPError as exc:
        raise RuntimeError(f"LFPS download failed with HTTP {exc.code}") from exc
    except urllib.error.URLError as exc:
        raise RuntimeError(f"LFPS download failed: {exc.reason}") from exc
    return "live"


def extract_archive(archive_path: Path, extract_dir: Path) -> None:
    with zipfile.ZipFile(archive_path) as archive:
        archive.extractall(extract_dir)


def find_product_tif(extract_dir: Path, required_bands: int) -> Path:
    candidates: list[tuple[int, Path]] = []
    for path in sorted(extract_dir.rglob("*")):
        if not path.is_file() or path.suffix.lower() not in RASTER_SUFFIXES:
            continue
        with rasterio.open(path) as dataset:
            candidates.append((dataset.count, path.resolve()))

    if not candidates:
        raise RuntimeError(f"LFPS archive did not contain any GeoTIFF products: {extract_dir}")

    exact = [path for count, path in candidates if count == required_bands]
    if len(exact) == 1:
        return exact[0]

    multi = [path for count, path in candidates if count >= required_bands]
    if len(multi) == 1:
        return multi[0]

    preview = ", ".join(path.name for _, path in candidates[:6])
    raise RuntimeError(f"unable to identify a unique LFPS multiband product GeoTIFF: {preview}")


def band_mapping_from_descriptions(dataset: rasterio.io.DatasetReader, layers: list[LayerRequest]) -> Optional[dict[str, int]]:
    normalized_expected = {normalize_key(layer.layer_code): layer.role_name for layer in layers}
    mapping: dict[str, int] = {}

    for band_index, description in enumerate(dataset.descriptions, start=1):
        normalized_description = normalize_key(description or "")
        if not normalized_description:
            continue
        role_name = normalized_expected.get(normalized_description)
        if role_name is None:
            continue
        mapping[role_name] = band_index

    if len(mapping) == len(layers):
        return mapping
    return None


def split_multiband_product(product_tif: Path, split_dir: Path, manifest: LandfireLfpsSourceManifest) -> dict[str, Path]:
    layers = requested_layers(manifest)
    outputs: dict[str, Path] = {}

    with rasterio.open(product_tif) as dataset:
        if dataset.count < len(layers):
            raise RuntimeError(
                f"LFPS product has {dataset.count} bands but {len(layers)} requested layers were expected"
            )

        band_mapping = band_mapping_from_descriptions(dataset, layers)
        if band_mapping is None:
            band_mapping = {
                layer.role_name: band_index for band_index, layer in enumerate(layers, start=1)
            }

        for layer in layers:
            band_index = band_mapping[layer.role_name]
            output_path = split_dir / layer.output_filename
            profile = dataset.profile.copy()
            profile.update(count=1)
            with rasterio.open(output_path, "w", **profile) as output:
                output.write(dataset.read(band_index), 1)
                output.set_band_description(1, layer.layer_code)
            outputs[layer.role_name] = output_path

    return outputs


def write_single_band_tif(
    output_path: Path,
    profile: dict[str, Any],
    array: numpy.ndarray,
    *,
    description: str,
    nodata: Optional[float],
) -> None:
    single_band_profile = profile.copy()
    single_band_profile.update(count=1, dtype=str(array.dtype))
    if nodata is not None:
        single_band_profile["nodata"] = nodata
    with rasterio.open(output_path, "w", **single_band_profile) as output:
        output.write(array, 1)
        output.set_band_description(1, description)


def convert_slope_aspect_to_components(split_dir: Path, split_paths: dict[str, Path]) -> tuple[Path, Path]:
    slope_degrees_path = split_paths["slope_degrees"]
    aspect_degrees_path = split_paths["aspect_degrees"]

    with rasterio.open(slope_degrees_path) as slope_dataset, rasterio.open(aspect_degrees_path) as aspect_dataset:
        if slope_dataset.width != aspect_dataset.width or slope_dataset.height != aspect_dataset.height:
            raise RuntimeError("LFPS slope_degrees and aspect_degrees rasters do not match")

        slope_degrees = slope_dataset.read(1).astype("float64")
        aspect_degrees = aspect_dataset.read(1).astype("float64")
        nodata_mask = numpy.zeros(slope_degrees.shape, dtype=bool)
        if slope_dataset.nodata is not None:
            nodata_mask |= numpy.isclose(slope_degrees, float(slope_dataset.nodata))
        if aspect_dataset.nodata is not None:
            nodata_mask |= numpy.isclose(aspect_degrees, float(aspect_dataset.nodata))

        magnitude = numpy.tan(numpy.maximum(slope_degrees, 0.0) * (numpy.pi / 180.0))
        upslope_degrees = numpy.mod(numpy.mod(aspect_degrees, 360.0) + 180.0, 360.0)
        azimuth_radians = upslope_degrees * (numpy.pi / 180.0)
        slope_x = numpy.round(magnitude * numpy.sin(azimuth_radians) * 1000.0, 3).astype("float32")
        slope_y = numpy.round(magnitude * numpy.cos(azimuth_radians) * 1000.0, 3).astype("float32")

        nodata_value = None
        if nodata_mask.any():
            nodata_value = float(slope_dataset.nodata if slope_dataset.nodata is not None else -9999.0)
            slope_x[nodata_mask] = nodata_value
            slope_y[nodata_mask] = nodata_value

        slope_x_path = split_dir / "slope_x_permille.tif"
        slope_y_path = split_dir / "slope_y_permille.tif"
        write_single_band_tif(
            slope_x_path,
            slope_dataset.profile,
            slope_x,
            description="slope_x_permille",
            nodata=nodata_value,
        )
        write_single_band_tif(
            slope_y_path,
            slope_dataset.profile,
            slope_y,
            description="slope_y_permille",
            nodata=nodata_value,
        )

    return slope_x_path, slope_y_path


def write_landfire_manifest(
    output_path: Path,
    manifest: LandfireLfpsSourceManifest,
    split_paths: dict[str, Path],
) -> None:
    output_dir = output_path.parent
    with output_path.open("w", newline="") as output:
        output.write("format=wf_landfire_landscape_source_v1\n")
        output.write(f"target_grid={relative_path(output_dir, split_paths['fuel_model_id'])}\n")
        output.write(f"fuel_model_id={relative_path(output_dir, split_paths['fuel_model_id'])}\n")
        output.write(f"elevation_m={relative_path(output_dir, split_paths['elevation_m'])}\n")
        output.write(f"canopy_cover_pct={relative_path(output_dir, split_paths['canopy_cover_pct'])}\n")
        output.write(f"canopy_base_height_dm={relative_path(output_dir, split_paths['canopy_base_height_dm'])}\n")
        output.write(f"canopy_bulk_density_gpm3={relative_path(output_dir, split_paths['canopy_bulk_density_gpm3'])}\n")
        output.write(f"slope_x_permille={relative_path(output_dir, split_paths['slope_x_permille'])}\n")
        output.write(f"slope_y_permille={relative_path(output_dir, split_paths['slope_y_permille'])}\n")
        if "burnable_mask" in split_paths:
            output.write(f"burnable_mask={relative_path(output_dir, split_paths['burnable_mask'])}\n")
        output.write(f"fuel_model_id_nodata={manifest.fuel_model_id_nodata}\n")


def prepare(
    manifest: LandfireLfpsSourceManifest,
    output_dir: Path,
    *,
    download_archive_path: Optional[Path],
    timeout_seconds: float,
    poll_interval_seconds: float,
) -> dict[str, Any]:
    ensure_output_dir_ready(output_dir)
    download_dir = output_dir / "download"
    extract_dir = output_dir / "extracted"
    split_dir = output_dir / "split"
    download_dir.mkdir(parents=True, exist_ok=True)
    extract_dir.mkdir(parents=True, exist_ok=True)
    split_dir.mkdir(parents=True, exist_ok=True)

    job_id: Optional[str] = None
    status = "archive"
    download_url: Optional[str] = None
    if download_archive_path is None:
        job_id = submit_job(manifest)
        status, download_url = wait_for_job_completion(
            manifest,
            job_id,
            timeout_seconds=timeout_seconds,
            poll_interval_seconds=poll_interval_seconds,
        )

    archive_path = download_dir / "landfire_lfps_download.zip"
    download_mode = copy_or_download_archive(
        archive_path,
        download_archive_path=download_archive_path,
        download_url=download_url,
    )

    extract_archive(archive_path, extract_dir)
    product_tif = find_product_tif(extract_dir, len(requested_layers(manifest)))
    split_paths = split_multiband_product(product_tif, split_dir, manifest)
    slope_x_path, slope_y_path = convert_slope_aspect_to_components(split_dir, split_paths)
    split_paths["slope_x_permille"] = slope_x_path
    split_paths["slope_y_permille"] = slope_y_path
    landfire_manifest = output_dir / "landfire_source.manifest"
    write_landfire_manifest(landfire_manifest, manifest, split_paths)

    return {
        "landfire_manifest": landfire_manifest,
        "archive_path": archive_path,
        "product_tif": product_tif,
        "download_mode": download_mode,
        "job_id": job_id or "offline",
        "status": status,
        "requested_layers": len(requested_layers(manifest)),
    }


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-manifest", required=True)
    parser.add_argument("--output-dir", required=True)
    parser.add_argument("--download-archive")
    parser.add_argument("--timeout-seconds", type=float, default=900.0)
    parser.add_argument("--poll-interval-seconds", type=float, default=10.0)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    manifest = load_manifest(Path(args.source_manifest).resolve())
    output_dir = Path(args.output_dir).resolve()
    download_archive_path = Path(args.download_archive).resolve() if args.download_archive else None
    result = prepare(
        manifest,
        output_dir,
        download_archive_path=download_archive_path,
        timeout_seconds=max(1.0, args.timeout_seconds),
        poll_interval_seconds=max(1.0, args.poll_interval_seconds),
    )
    print(
        "LANDFIRE_LFPS_READY"
        f" source_manifest={manifest.manifest_path}"
        f" archive_path={result['archive_path']}"
        f" product_tif={result['product_tif']}"
        f" landfire_manifest={result['landfire_manifest']}"
        f" download_mode={result['download_mode']}"
        f" job_id={result['job_id']}"
        f" status={result['status']}"
        f" layers={result['requested_layers']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
