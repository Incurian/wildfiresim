from __future__ import annotations

import argparse
import hashlib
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
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Callable, Dict, Iterable, Optional

try:
    import numpy
    import rasterio
except ImportError as exc:  # pragma: no cover - managed smoke path covers the real import.
    raise SystemExit(
        "rasterio is not available. Run scripts/install_gis_deps.ps1 first."
    ) from exc


ZIP_URL_PATTERN = re.compile(r"https?://[^\s\"']+?\.zip(?:\?[^\s\"']*)?", re.IGNORECASE)
RASTER_SUFFIXES = {".tif", ".tiff"}
TRANSIENT_HTTP_CODES = {408, 425, 429, 500, 502, 503, 504}
KNOWN_OUTPUT_NAMES = {"download", "extracted", "split", "landfire_source.manifest", "lfps_run.json"}


@dataclass(frozen=True)
class LayerRequest:
    role_name: str
    layer_spec: str
    output_filename: str
    version: Optional[str] = None


@dataclass(frozen=True)
class ResolvedLayerRequest:
    role_name: str
    layer_spec: str
    layer_code: str
    output_filename: str
    version: Optional[str] = None


@dataclass(frozen=True)
class RequestPolicy:
    retries: int
    retry_delay_seconds: float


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
    resolve_layers: bool
    products_catalog_json_path: Optional[Path]
    elevation_layer: str
    elevation_layer_version: Optional[str]
    slope_degrees_layer: str
    slope_degrees_layer_version: Optional[str]
    aspect_degrees_layer: str
    aspect_degrees_layer_version: Optional[str]
    fuel_model_id_layer: str
    fuel_model_id_layer_version: Optional[str]
    canopy_cover_pct_layer: str
    canopy_cover_pct_layer_version: Optional[str]
    canopy_base_height_dm_layer: str
    canopy_base_height_dm_layer_version: Optional[str]
    canopy_bulk_density_gpm3_layer: str
    canopy_bulk_density_gpm3_layer_version: Optional[str]
    burnable_mask_layer: Optional[str]
    burnable_mask_layer_version: Optional[str]
    fuel_model_id_nodata: int


def trim(value: str) -> str:
    return value.strip()


def resolve_path(base_dir: Path, value: str) -> Path:
    path = Path(value)
    return path if path.is_absolute() else base_dir / path


def now_utc_iso() -> str:
    return datetime.now(timezone.utc).replace(microsecond=0).isoformat().replace("+00:00", "Z")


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


def parse_bool(value: str, *, key_name: str) -> bool:
    normalized = trim(value).lower()
    if normalized in {"1", "true", "yes", "y", "on"}:
        return True
    if normalized in {"0", "false", "no", "n", "off"}:
        return False
    raise RuntimeError(f"invalid boolean for {key_name}: {value}")


def ensure_output_dir_ready(path: Path, *, allow_existing: bool) -> None:
    if path.exists():
        if not path.is_dir():
            raise RuntimeError(f"output path is not a directory: {path}")
        if not allow_existing and any(path.iterdir()):
            raise RuntimeError(f"output directory must be empty: {path}")
        if allow_existing:
            unexpected = sorted(item.name for item in path.iterdir() if item.name not in KNOWN_OUTPUT_NAMES)
            if unexpected:
                preview = ", ".join(unexpected[:6])
                raise RuntimeError(
                    f"resume/reuse output directory contains unexpected entries: {preview}"
                )
    else:
        path.mkdir(parents=True, exist_ok=True)


def reset_work_dir(path: Path) -> None:
    if path.exists():
        shutil.rmtree(path)
    path.mkdir(parents=True, exist_ok=True)


def load_manifest(manifest_path: Path) -> LandfireLfpsSourceManifest:
    entries = parse_key_value_file(manifest_path)
    if entries.get("format", "").lower() != "wf_landfire_lfps_source_v1":
        raise RuntimeError("LFPS source manifest format must be wf_landfire_lfps_source_v1")

    base_dir = manifest_path.parent

    def require_value(key: str) -> str:
        if key not in entries:
            raise RuntimeError(f"missing required LFPS source manifest key: {key}")
        return trim(entries[key])

    def optional_version(key: str) -> Optional[str]:
        if key not in entries:
            return None
        value = trim(entries[key])
        return value or None

    manifest = LandfireLfpsSourceManifest(
        manifest_path=manifest_path,
        api_base_url=trim(entries.get("api_base_url", "https://lfps.usgs.gov/api")).rstrip("/"),
        email=require_value("email"),
        area_of_interest=require_value("area_of_interest"),
        area_of_interest_coordinate_system=require_value("area_of_interest_coordinate_system"),
        output_projection=trim(entries["output_projection"]) if "output_projection" in entries else None,
        output_resolution=trim(entries["output_resolution"]) if "output_resolution" in entries else None,
        resample_method=trim(entries["resample_method"]) if "resample_method" in entries else None,
        resolve_layers=parse_bool(entries["resolve_layers"], key_name="resolve_layers")
        if "resolve_layers" in entries
        else False,
        products_catalog_json_path=resolve_path(base_dir, entries["products_catalog_json"])
        if "products_catalog_json" in entries
        else None,
        elevation_layer=require_value("elevation_layer"),
        elevation_layer_version=optional_version("elevation_layer_version"),
        slope_degrees_layer=require_value("slope_degrees_layer"),
        slope_degrees_layer_version=optional_version("slope_degrees_layer_version"),
        aspect_degrees_layer=require_value("aspect_degrees_layer"),
        aspect_degrees_layer_version=optional_version("aspect_degrees_layer_version"),
        fuel_model_id_layer=require_value("fuel_model_id_layer"),
        fuel_model_id_layer_version=optional_version("fuel_model_id_layer_version"),
        canopy_cover_pct_layer=require_value("canopy_cover_pct_layer"),
        canopy_cover_pct_layer_version=optional_version("canopy_cover_pct_layer_version"),
        canopy_base_height_dm_layer=require_value("canopy_base_height_dm_layer"),
        canopy_base_height_dm_layer_version=optional_version("canopy_base_height_dm_layer_version"),
        canopy_bulk_density_gpm3_layer=require_value("canopy_bulk_density_gpm3_layer"),
        canopy_bulk_density_gpm3_layer_version=optional_version("canopy_bulk_density_gpm3_layer_version"),
        burnable_mask_layer=trim(entries["burnable_mask_layer"]) if "burnable_mask_layer" in entries else None,
        burnable_mask_layer_version=optional_version("burnable_mask_layer_version"),
        fuel_model_id_nodata=int(entries.get("fuel_model_id_nodata", "99")),
    )

    raw_specs = [normalize_key(request.layer_spec) for request in requested_layers(manifest)]
    duplicates = sorted({spec for spec in raw_specs if raw_specs.count(spec) > 1})
    if duplicates:
        preview = ", ".join(duplicates[:6])
        raise RuntimeError(f"LFPS source manifest contains duplicate layer specs: {preview}")

    return manifest


def requested_layers(manifest: LandfireLfpsSourceManifest) -> list[LayerRequest]:
    requests = [
        LayerRequest("elevation_m", manifest.elevation_layer, "elevation_m.tif", manifest.elevation_layer_version),
        LayerRequest(
            "slope_degrees",
            manifest.slope_degrees_layer,
            "slope_degrees.tif",
            manifest.slope_degrees_layer_version,
        ),
        LayerRequest(
            "aspect_degrees",
            manifest.aspect_degrees_layer,
            "aspect_degrees.tif",
            manifest.aspect_degrees_layer_version,
        ),
        LayerRequest(
            "fuel_model_id",
            manifest.fuel_model_id_layer,
            "fuel_model_id.tif",
            manifest.fuel_model_id_layer_version,
        ),
        LayerRequest(
            "canopy_cover_pct",
            manifest.canopy_cover_pct_layer,
            "canopy_cover_pct.tif",
            manifest.canopy_cover_pct_layer_version,
        ),
        LayerRequest(
            "canopy_base_height_dm",
            manifest.canopy_base_height_dm_layer,
            "canopy_base_height_dm.tif",
            manifest.canopy_base_height_dm_layer_version,
        ),
        LayerRequest(
            "canopy_bulk_density_gpm3",
            manifest.canopy_bulk_density_gpm3_layer,
            "canopy_bulk_density_gpm3.tif",
            manifest.canopy_bulk_density_gpm3_layer_version,
        ),
    ]
    if manifest.burnable_mask_layer is not None:
        requests.append(
            LayerRequest(
                "burnable_mask",
                manifest.burnable_mask_layer,
                "burnable_mask.tif",
                manifest.burnable_mask_layer_version,
            )
        )
    return requests


def relative_path(from_dir: Path, target_path: Path) -> str:
    return os.path.relpath(target_path, start=from_dir)


def encode_query(params: Dict[str, str]) -> str:
    return "&".join(
        f"{urllib.parse.quote(key, safe='')}={urllib.parse.quote(value, safe='')}"
        for key, value in params.items()
    )


def normalize_key(value: str) -> str:
    return re.sub(r"[^a-z0-9]+", "", value.lower())


def normalize_version(value: str) -> str:
    parts = re.findall(r"\d+", value)
    if parts:
        return ".".join(str(int(part)) for part in parts)
    return value.strip().lower()


def version_key(value: str) -> tuple[int, ...]:
    parts = re.findall(r"\d+", value)
    if parts:
        return tuple(int(part) for part in parts)
    return (0,)


def retry_delay_seconds(base_delay_seconds: float, attempt_index: int) -> float:
    return max(0.5, base_delay_seconds) * (2 ** attempt_index)


def request_bytes(
    url: str,
    *,
    headers: Dict[str, str],
    timeout_seconds: float,
    request_policy: RequestPolicy,
    operation_name: str,
) -> bytes:
    request = urllib.request.Request(url, headers=headers)
    attempts = max(0, request_policy.retries) + 1

    for attempt_index in range(attempts):
        try:
            with urllib.request.urlopen(request, timeout=timeout_seconds) as response:
                return response.read()
        except urllib.error.HTTPError as exc:
            error_body = exc.read().decode("utf-8", errors="replace").strip()
            if exc.code in TRANSIENT_HTTP_CODES and attempt_index + 1 < attempts:
                time.sleep(retry_delay_seconds(request_policy.retry_delay_seconds, attempt_index))
                continue
            if error_body:
                raise RuntimeError(f"{operation_name} failed with HTTP {exc.code}: {error_body}") from exc
            raise RuntimeError(f"{operation_name} failed with HTTP {exc.code}") from exc
        except urllib.error.URLError as exc:
            if attempt_index + 1 < attempts:
                time.sleep(retry_delay_seconds(request_policy.retry_delay_seconds, attempt_index))
                continue
            raise RuntimeError(f"{operation_name} failed: {exc.reason}") from exc

    raise RuntimeError(f"{operation_name} exhausted all retry attempts")


def request_json(url: str, *, request_policy: RequestPolicy, operation_name: str) -> Any:
    body = request_bytes(
        url,
        headers={"Accept": "application/json", "User-Agent": "wildfiresim-lfs-prep/1"},
        timeout_seconds=30.0,
        request_policy=request_policy,
        operation_name=operation_name,
    ).decode("utf-8")

    try:
        return json.loads(body)
    except json.JSONDecodeError as exc:
        preview = body[:240].replace("\n", " ")
        raise RuntimeError(f"{operation_name} returned invalid JSON: {preview}") from exc


def load_products_catalog(
    manifest: LandfireLfpsSourceManifest,
    *,
    request_policy: RequestPolicy,
) -> tuple[list[dict[str, Any]], str]:
    if manifest.products_catalog_json_path is not None:
        payload = json.loads(manifest.products_catalog_json_path.read_text(encoding="utf-8"))
        source = str(manifest.products_catalog_json_path)
    else:
        url = f"{manifest.api_base_url}/products"
        payload = request_json(
            url,
            request_policy=request_policy,
            operation_name="LFPS products catalog request",
        )
        source = url

    products = payload.get("products") if isinstance(payload, dict) else None
    if not isinstance(products, list):
        raise RuntimeError("LFPS products catalog did not contain a products array")
    return products, source


def select_unique_layer_code(layer: LayerRequest, candidates: list[dict[str, Any]], context: str) -> str:
    unique_layer_codes = sorted(
        {
            str(candidate.get("layerName", "")).strip()
            for candidate in candidates
            if str(candidate.get("layerName", "")).strip()
        }
    )
    if len(unique_layer_codes) != 1:
        preview = ", ".join(unique_layer_codes[:6])
        raise RuntimeError(
            f"LFPS layer resolution for {layer.role_name} using {context} was ambiguous: {preview}"
        )
    return unique_layer_codes[0]


def resolve_catalog_layer(layer: LayerRequest, products: list[dict[str, Any]]) -> str:
    spec_key = normalize_key(layer.layer_spec)
    exact_matches = [
        product
        for product in products
        if normalize_key(str(product.get("layerName", ""))) == spec_key
    ]
    if exact_matches:
        candidates = exact_matches
        if layer.version is not None and normalize_key(layer.version) != "latest":
            wanted_version = normalize_version(layer.version)
            candidates = [
                product
                for product in candidates
                if normalize_version(str(product.get("version", ""))) == wanted_version
            ]
            if not candidates:
                raise RuntimeError(
                    f"LFPS exact layer {layer.layer_spec} did not match version {layer.version}"
                )
        return select_unique_layer_code(layer, candidates, f"exact layer {layer.layer_spec}")

    acronym_matches = [
        product
        for product in products
        if normalize_key(str(product.get("acronym", ""))) == spec_key
    ]
    if not acronym_matches:
        raise RuntimeError(
            f"LFPS products catalog did not contain a layer code or acronym matching {layer.layer_spec}"
        )

    candidates = acronym_matches
    if layer.version is not None and normalize_key(layer.version) != "latest":
        wanted_version = normalize_version(layer.version)
        candidates = [
            product
            for product in candidates
            if normalize_version(str(product.get("version", ""))) == wanted_version
        ]
        if not candidates:
            raise RuntimeError(
                f"LFPS products catalog did not contain acronym {layer.layer_spec} at version {layer.version}"
            )
        return select_unique_layer_code(
            layer,
            candidates,
            f"acronym {layer.layer_spec} version {layer.version}",
        )

    latest_version = max(version_key(str(product.get("version", "0"))) for product in candidates)
    latest_candidates = [
        product for product in candidates if version_key(str(product.get("version", "0"))) == latest_version
    ]
    return select_unique_layer_code(layer, latest_candidates, f"acronym {layer.layer_spec} latest")


def resolve_layer_requests(
    manifest: LandfireLfpsSourceManifest,
    *,
    request_policy: RequestPolicy,
) -> tuple[list[ResolvedLayerRequest], Optional[str]]:
    layers = requested_layers(manifest)
    if not manifest.resolve_layers:
        resolved = [
            ResolvedLayerRequest(
                role_name=layer.role_name,
                layer_spec=layer.layer_spec,
                layer_code=layer.layer_spec,
                output_filename=layer.output_filename,
                version=layer.version,
            )
            for layer in layers
        ]
        return validate_resolved_layers(resolved), None

    products, catalog_source = load_products_catalog(manifest, request_policy=request_policy)
    resolved = [
        ResolvedLayerRequest(
            role_name=layer.role_name,
            layer_spec=layer.layer_spec,
            layer_code=resolve_catalog_layer(layer, products),
            output_filename=layer.output_filename,
            version=layer.version,
        )
        for layer in layers
    ]
    return validate_resolved_layers(resolved), catalog_source


def validate_resolved_layers(layers: list[ResolvedLayerRequest]) -> list[ResolvedLayerRequest]:
    resolved_codes = [normalize_key(layer.layer_code) for layer in layers]
    duplicates = sorted({code for code in resolved_codes if resolved_codes.count(code) > 1})
    if duplicates:
        preview = ", ".join(duplicates[:6])
        raise RuntimeError(f"LFPS layer resolution produced duplicate layer codes: {preview}")
    return layers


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


def build_submit_url(manifest: LandfireLfpsSourceManifest, layers: list[ResolvedLayerRequest]) -> str:
    params = {
        "Email": manifest.email,
        "Area_Of_Interest": manifest.area_of_interest,
        "Area_Of_Interest_Coordinate_System": manifest.area_of_interest_coordinate_system,
        "Layer_List": ";".join(layer.layer_code for layer in layers),
    }
    if manifest.output_projection is not None:
        params["Output_Projection"] = manifest.output_projection
    if manifest.output_resolution is not None:
        params["Output_Resolution"] = manifest.output_resolution
    if manifest.resample_method is not None:
        params["Resample_Method"] = manifest.resample_method
    return f"{manifest.api_base_url}/job/submit?{encode_query(params)}"


def submit_job(
    manifest: LandfireLfpsSourceManifest,
    layers: list[ResolvedLayerRequest],
    *,
    request_policy: RequestPolicy,
) -> str:
    payload = request_json(
        build_submit_url(manifest, layers),
        request_policy=request_policy,
        operation_name="LFPS submit request",
    )
    return extract_job_id(payload)


def status_url(manifest: LandfireLfpsSourceManifest, job_id: str) -> str:
    return f"{manifest.api_base_url}/job/status?{encode_query({'JobId': job_id})}"


def healthcheck_url(manifest: LandfireLfpsSourceManifest) -> str:
    return f"{manifest.api_base_url}/healthCheck"


def run_healthcheck(
    manifest: LandfireLfpsSourceManifest,
    *,
    request_policy: RequestPolicy,
) -> Any:
    payload = request_json(
        healthcheck_url(manifest),
        request_policy=request_policy,
        operation_name="LFPS healthCheck request",
    )
    if isinstance(payload, dict) and payload.get("success") is False:
        raise RuntimeError(f"LFPS healthCheck reported failure: {payload}")
    return payload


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
    request_policy: RequestPolicy,
    on_status_update: Optional[Callable[[dict[str, Any]], None]] = None,
) -> tuple[str, str]:
    deadline = time.monotonic() + timeout_seconds
    last_status = ""

    while True:
        payload = request_json(
            status_url(manifest, job_id),
            request_policy=request_policy,
            operation_name=f"LFPS status request for job {job_id}",
        )
        status = extract_status(payload)
        download_url = extract_download_url(payload)
        messages = extract_messages(payload)[:4]

        if on_status_update is not None:
            status_update: dict[str, Any] = {"observed_at_utc": now_utc_iso()}
            if status:
                status_update["status"] = status
            if download_url is not None:
                status_update["download_url"] = download_url
            if messages:
                status_update["messages"] = messages
            on_status_update(status_update)

        if download_url is not None:
            return status or "completed", download_url

        if status:
            last_status = status
            if is_success_status(status):
                raise RuntimeError(
                    "LFPS job completed without a downloadable zip URL in the status payload"
                )
            if is_failure_status(status):
                preview = "; ".join(messages)
                if preview:
                    raise RuntimeError(f"LFPS job {job_id} ended with status {status}: {preview}")
                raise RuntimeError(f"LFPS job {job_id} ended with status {status}")

        if time.monotonic() >= deadline:
            waited = int(round(timeout_seconds))
            raise RuntimeError(
                f"timed out waiting for LFPS job {job_id} after {waited}s; last_status={last_status or 'unknown'}"
            )

        time.sleep(max(1.0, poll_interval_seconds))


def download_file(
    url: str,
    destination_path: Path,
    *,
    request_policy: RequestPolicy,
    operation_name: str,
) -> None:
    request = urllib.request.Request(url, headers={"User-Agent": "wildfiresim-lfs-prep/1"})
    attempts = max(0, request_policy.retries) + 1
    temporary_path = destination_path.with_suffix(destination_path.suffix + ".part")

    for attempt_index in range(attempts):
        try:
            if temporary_path.exists():
                temporary_path.unlink()
            with urllib.request.urlopen(request, timeout=120.0) as response:
                with temporary_path.open("wb") as output:
                    shutil.copyfileobj(response, output)
            temporary_path.replace(destination_path)
            return
        except urllib.error.HTTPError as exc:
            error_body = exc.read().decode("utf-8", errors="replace").strip()
            if exc.code in TRANSIENT_HTTP_CODES and attempt_index + 1 < attempts:
                time.sleep(retry_delay_seconds(request_policy.retry_delay_seconds, attempt_index))
                continue
            if error_body:
                raise RuntimeError(f"{operation_name} failed with HTTP {exc.code}: {error_body}") from exc
            raise RuntimeError(f"{operation_name} failed with HTTP {exc.code}") from exc
        except urllib.error.URLError as exc:
            if attempt_index + 1 < attempts:
                time.sleep(retry_delay_seconds(request_policy.retry_delay_seconds, attempt_index))
                continue
            raise RuntimeError(f"{operation_name} failed: {exc.reason}") from exc
        finally:
            if temporary_path.exists() and destination_path.exists():
                temporary_path.unlink(missing_ok=True)

    raise RuntimeError(f"{operation_name} exhausted all retry attempts")


def copy_or_download_archive(
    archive_destination: Path,
    *,
    download_archive_path: Optional[Path],
    download_url: Optional[str],
    request_policy: RequestPolicy,
    reuse_existing_archive: bool,
) -> str:
    if reuse_existing_archive and archive_destination.exists() and archive_destination.stat().st_size > 0:
        return "cache"
    if download_archive_path is not None:
        shutil.copyfile(download_archive_path, archive_destination)
        return "archive"
    if download_url is None:
        raise RuntimeError("download_url is required when replaying a local archive is not requested")

    download_file(
        download_url,
        archive_destination,
        request_policy=request_policy,
        operation_name="LFPS archive download",
    )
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


def band_mapping_from_descriptions(
    dataset: rasterio.io.DatasetReader,
    layers: list[ResolvedLayerRequest],
) -> Optional[dict[str, int]]:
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


def split_multiband_product(
    product_tif: Path,
    split_dir: Path,
    layers: list[ResolvedLayerRequest],
) -> dict[str, Path]:
    outputs: dict[str, Path] = {}

    with rasterio.open(product_tif) as dataset:
        if dataset.count < len(layers):
            raise RuntimeError(
                f"LFPS product has {dataset.count} bands but {len(layers)} requested layers were expected"
            )

        band_mapping = band_mapping_from_descriptions(dataset, layers)
        if band_mapping is None:
            # If descriptions are unusable, fall back to LFPS request order and keep the layer order stable.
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

        # LFPS aspect points downslope; convert to upslope azimuth, then convert slope degrees to permille x/y.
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
    with output_path.open("w", newline="", encoding="utf-8") as output:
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


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as input_file:
        while True:
            chunk = input_file.read(1024 * 1024)
            if not chunk:
                break
            digest.update(chunk)
    return digest.hexdigest()


def write_run_metadata(path: Path, payload: dict[str, Any]) -> None:
    path.write_text(json.dumps(payload, indent=2, sort_keys=True) + "\n", encoding="utf-8")


def prepare(
    manifest: LandfireLfpsSourceManifest,
    output_dir: Path,
    *,
    download_archive_path: Optional[Path],
    resume_job_id: Optional[str],
    skip_health_check: bool,
    timeout_seconds: float,
    poll_interval_seconds: float,
    request_policy: RequestPolicy,
    reuse_existing_archive: bool,
) -> dict[str, Any]:
    allow_existing_output = resume_job_id is not None or reuse_existing_archive
    ensure_output_dir_ready(output_dir, allow_existing=allow_existing_output)

    download_dir = output_dir / "download"
    extract_dir = output_dir / "extracted"
    split_dir = output_dir / "split"
    download_dir.mkdir(parents=True, exist_ok=True)
    archive_path = download_dir / "landfire_lfps_download.zip"
    metadata_path = output_dir / "lfps_run.json"

    previous_status_history: list[dict[str, Any]] = []
    if allow_existing_output and metadata_path.exists():
        try:
            previous_payload = json.loads(metadata_path.read_text(encoding="utf-8"))
            previous_status_history = list(previous_payload.get("job", {}).get("status_history", []))
        except json.JSONDecodeError:
            previous_status_history = []

    metadata: dict[str, Any] = {
        "started_at_utc": now_utc_iso(),
        "completed_at_utc": None,
        "state": "running",
        "manifest_path": str(manifest.manifest_path),
        "api_base_url": manifest.api_base_url,
        "mode": "archive" if download_archive_path is not None else "live",
        "resolve_layers": manifest.resolve_layers,
        "products_catalog_source": None,
        "requested_layers": [
            {
                "role_name": layer.role_name,
                "layer_spec": layer.layer_spec,
                "version": layer.version,
            }
            for layer in requested_layers(manifest)
        ],
        "resolved_layers": [],
        "healthcheck": None,
        "job": {
            "job_id": resume_job_id,
            "submission_mode": "resume"
            if resume_job_id is not None
            else ("offline" if download_archive_path is not None else "submit"),
            "status_history": previous_status_history if resume_job_id is not None else [],
            "final_status": "archive" if download_archive_path is not None else None,
        },
        "download": {
            "mode": None,
            "source_override_path": str(download_archive_path) if download_archive_path is not None else None,
            "url": None,
            "archive_path": str(archive_path),
            "archive_sha256": None,
            "reuse_existing_archive": reuse_existing_archive,
        },
        "outputs": {},
    }

    def save_metadata() -> None:
        write_run_metadata(metadata_path, metadata)

    def record_status(status_update: dict[str, Any]) -> None:
        history = metadata["job"]["status_history"]
        if history and history[-1] == status_update:
            return
        history.append(status_update)
        save_metadata()

    save_metadata()

    try:
        resolved_layers, catalog_source = resolve_layer_requests(manifest, request_policy=request_policy)
        metadata["products_catalog_source"] = catalog_source
        metadata["resolved_layers"] = [
            {
                "role_name": layer.role_name,
                "layer_spec": layer.layer_spec,
                "layer_code": layer.layer_code,
                "version": layer.version,
            }
            for layer in resolved_layers
        ]
        save_metadata()

        status = "archive"
        download_url: Optional[str] = None
        job_id = resume_job_id

        if download_archive_path is None:
            if not skip_health_check:
                metadata["healthcheck"] = run_healthcheck(manifest, request_policy=request_policy)
                save_metadata()

            if job_id is None:
                job_id = submit_job(manifest, resolved_layers, request_policy=request_policy)
                metadata["job"]["job_id"] = job_id
                metadata["job"]["submission_mode"] = "submit"
                save_metadata()

            status, download_url = wait_for_job_completion(
                manifest,
                job_id,
                timeout_seconds=timeout_seconds,
                poll_interval_seconds=poll_interval_seconds,
                request_policy=request_policy,
                on_status_update=record_status,
            )
            metadata["job"]["final_status"] = status
            metadata["download"]["url"] = download_url
            save_metadata()

        download_mode = copy_or_download_archive(
            archive_path,
            download_archive_path=download_archive_path,
            download_url=download_url,
            request_policy=request_policy,
            reuse_existing_archive=reuse_existing_archive,
        )
        metadata["download"]["mode"] = download_mode
        metadata["download"]["archive_sha256"] = sha256_file(archive_path)
        save_metadata()

        reset_work_dir(extract_dir)
        reset_work_dir(split_dir)

        extract_archive(archive_path, extract_dir)
        product_tif = find_product_tif(extract_dir, len(resolved_layers))
        split_paths = split_multiband_product(product_tif, split_dir, resolved_layers)
        slope_x_path, slope_y_path = convert_slope_aspect_to_components(split_dir, split_paths)
        split_paths["slope_x_permille"] = slope_x_path
        split_paths["slope_y_permille"] = slope_y_path
        landfire_manifest = output_dir / "landfire_source.manifest"
        write_landfire_manifest(landfire_manifest, manifest, split_paths)

        metadata["outputs"] = {
            "product_tif": str(product_tif),
            "landfire_manifest": str(landfire_manifest),
            "split_dir": str(split_dir),
        }
        metadata["state"] = "succeeded"
        save_metadata()

        return {
            "landfire_manifest": landfire_manifest,
            "archive_path": archive_path,
            "metadata_path": metadata_path,
            "product_tif": product_tif,
            "download_mode": download_mode,
            "job_id": job_id or "offline",
            "status": status,
            "requested_layers": len(resolved_layers),
            "catalog_source": catalog_source or "explicit",
        }
    except Exception as exc:
        metadata["state"] = "failed"
        metadata["error"] = str(exc)
        save_metadata()
        raise
    finally:
        metadata["completed_at_utc"] = now_utc_iso()
        save_metadata()


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source-manifest", required=True)
    parser.add_argument("--output-dir", required=True)
    parser.add_argument("--download-archive")
    parser.add_argument("--resume-job-id")
    parser.add_argument("--skip-health-check", action="store_true")
    parser.add_argument("--timeout-seconds", type=float, default=900.0)
    parser.add_argument("--poll-interval-seconds", type=float, default=10.0)
    parser.add_argument("--request-retries", type=int, default=3)
    parser.add_argument("--request-retry-delay-seconds", type=float, default=3.0)
    parser.add_argument("--reuse-existing-archive", action="store_true")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    manifest = load_manifest(Path(args.source_manifest).resolve())
    output_dir = Path(args.output_dir).resolve()
    download_archive_path = Path(args.download_archive).resolve() if args.download_archive else None
    resume_job_id = trim(args.resume_job_id) if args.resume_job_id else None
    request_policy = RequestPolicy(
        retries=max(0, args.request_retries),
        retry_delay_seconds=max(0.5, args.request_retry_delay_seconds),
    )
    result = prepare(
        manifest,
        output_dir,
        download_archive_path=download_archive_path,
        resume_job_id=resume_job_id,
        skip_health_check=args.skip_health_check,
        timeout_seconds=max(1.0, args.timeout_seconds),
        poll_interval_seconds=max(1.0, args.poll_interval_seconds),
        request_policy=request_policy,
        reuse_existing_archive=args.reuse_existing_archive,
    )
    print(
        "LANDFIRE_LFPS_READY"
        f" source_manifest={manifest.manifest_path}"
        f" archive_path={result['archive_path']}"
        f" metadata_path={result['metadata_path']}"
        f" product_tif={result['product_tif']}"
        f" landfire_manifest={result['landfire_manifest']}"
        f" download_mode={result['download_mode']}"
        f" job_id={result['job_id']}"
        f" status={result['status']}"
        f" layers={result['requested_layers']}"
        f" catalog_source={result['catalog_source']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
