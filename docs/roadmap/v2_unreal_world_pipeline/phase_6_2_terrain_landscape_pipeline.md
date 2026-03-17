# Phase 6.2 - Terrain And Landscape Pipeline

## Overview

Phase 6.2 turns normalized terrain into a repo-owned Unreal Landscape workflow with deterministic alignment to the simulation grid. This is the first truly visual `v2` slice and the one that establishes whether the shared package family can drive a real Unreal world instead of only a bridge overlay.

The key success condition is not "nice terrain." It is "the same elevation package that drives the sim can be imported into Unreal Landscape with explicit, validated scale, origin, and orientation."

## Scope

Included:

- terrain export artifacts derived from normalized `elevation_m`
- optional Landscape layer masks derived from slope, burnability, or other normalized landscape fields
- explicit spatial transform metadata between simulation meters and Unreal centimeters
- editor automation to import or rebuild the Landscape asset and level state
- a repo-owned base world map that can host the imported Landscape

Deferred:

- large-world tiling and World Partition optimization beyond the first validated shape
- material polish beyond what is needed to validate layers and alignment
- vegetation and PCG placement
- runtime weather visuals

Excluded:

- a runtime procedural mesh terrain path
- hand-authored terrain edits as an acceptance requirement
- changing the simulation terrain solver to match Unreal

## Design Decisions And Rationale

- Prefer `.r16` heightmap output plus raw or grayscale layer-mask formats.
  - Epic's Landscape import path already supports Landscape-friendly file formats.
  - Raw 8-bit and 16-bit outputs avoid introducing new image-encoding dependencies into the core repo.
- Keep the export contract tile-ready even if the first acceptance gate uses one bounded Landscape.
  - The repo should not paint itself into a single-Landscape corner.
  - Even the first implementation should carry tile, bounds, and origin metadata that can scale later.
- Validate alignment before materials or content polish.
  - If the Landscape transform is wrong, every later vegetation or fire overlay feature will drift.
- Preserve the bridge overlay as the live fire layer.
  - Terrain import should complement the current Unreal client, not replace it.

## Implementation Details

Expected repo-core additions or extensions:

- `include/wf/unreal_export.hpp`, `src/unreal_export.cpp`: terrain export manifests, tile metadata, and alignment metadata
- `tools/wf_prepare_unreal_exports_main.cpp`: terrain artifact emission for heightmap and layer files
- `data/fixtures/unreal_terrain_sample/`: expected small terrain export fixture
- `docs/reference/unreal_world_export_contract.md`: terrain export schema and coordinate rules

Expected Unreal-project additions:

- `ue_client/Source/WildfireUEWorldBuilderEditor/Private/WildfireLandscapeBuilder*.cpp`: Landscape import and rebuild logic
- `ue_client/Source/WildfireUEWorldBuilderEditor/Public/WildfireLandscapeBuilder*.h`: public editor-facing interfaces if needed
- `ue_client/Content/Maps/WildfireWorld.umap`: repo-owned base world level
- `ue_client/Content/Materials/Landscape/`: only the minimum landscape material or layer assets required for validation

Expected phase outputs:

- terrain heightmap export
- terrain layer-mask exports
- terrain alignment manifest with:
  - simulation cell size
  - world origin
  - axis orientation
  - Z-scale rules
  - tile bounds
- repo-owned world map containing the imported Landscape

## Testing Strategy

- add a tiny fixture that exports a known height field and known bounds
- validate deterministic terrain export digests from the repo-side tool
- run headless Unreal world-build smoke that imports the Landscape and logs:
  - Landscape actor creation
  - imported component or tile counts
  - world transform
  - expected bounds
- compare the imported Landscape bounds against the export metadata
- add a bridge-plus-terrain smoke check once a map exists, proving the live fire overlay sits in the expected terrain coordinate system

## Recommended Future Focused Slices

- `unreal_terrain_export_artifacts`: emit heightmap, mask, and alignment metadata from normalized terrain
- `unreal_landscape_import_automation`: import or rebuild the Landscape from the export contract in headless editor mode
- `unreal_terrain_alignment_smoke`: validate map bounds and fire-overlay alignment against the simulation grid

## Phase Exit Criteria

- the repo emits a validated Unreal terrain export package from normalized terrain inputs
- Unreal editor automation can import or rebuild the Landscape without manual UI steps
- the imported Landscape matches the exported spatial metadata
- the current bridge-based fire overlay can be aligned to that Landscape in a reproducible way

## Documentation Updates

- update `docs/reference/unreal_client.md` once the repo owns a world map and Landscape build path
- update `docs/reference/project_snapshot.md` when the terrain world pipeline is validated
- update `docs/roadmap/v2_unreal_world_pipeline.md` if tiling or alignment rules materially change

## Official References

- https://dev.epicgames.com/documentation/en-us/unreal-engine/importing-and-exporting-landscape-heightmaps-in-unreal-engine
- https://dev.epicgames.com/documentation/en-us/unreal-engine/creating-and-using-custom-heightmaps-and-layers-in-unreal-engine
- https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Landscape/ALandscapeProxy/Import
- https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Editor/LandscapeEditor/FLandscapeImportHelper
