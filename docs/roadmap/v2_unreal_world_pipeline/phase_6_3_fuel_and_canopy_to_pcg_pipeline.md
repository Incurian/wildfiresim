# Phase 6.3 - Fuel And Canopy To PCG Pipeline

## Overview

Phase 6.3 turns normalized fuel and canopy data into Unreal vegetation inputs. The aim is not to mirror the simulation cell-for-cell. The aim is to make the Unreal world visually and semantically downstream of the same fuel truth the simulation uses.

This phase should deliver a deterministic, inspectable vegetation pipeline before any experimental biome features or runtime generation tricks are introduced.

## Scope

Included:

- fuel- and canopy-derived export masks from the normalized landscape package family
- a versioned mapping layer from simulation fuel semantics to Unreal visual biome classes
- repo-owned PCG graphs or equivalent deterministic vegetation authoring assets
- editor-time vegetation generation on top of the imported Landscape
- fixture-backed smoke validation of vegetation counts, categories, and bounds

Deferred:

- PCG Biome as an optional extension after the plain-PCG baseline
- runtime hierarchical generation
- GPU PCG optimization work
- species-level ecology or photoreal biome authoring

Excluded:

- one-actor-per-cell vegetation
- Unreal-side fuel semantics that do not map back to the normalized sim package
- direct provider parsing inside PCG graphs or Unreal content assets

## Design Decisions And Rationale

- Baseline on plain PCG first.
  - Epic's PCG framework already supports the world-building flow we need.
  - The PCG Biome docs describe that plugin as experimental, so it should not be a baseline acceptance dependency.
- Generate vegetation at editor time first, not through runtime hierarchical generation.
  - The repo currently values determinism, inspectability, and repeatable smoke paths over runtime world-population sophistication.
  - Runtime generation can be reconsidered later after the static pipeline is trustworthy.
- Keep fuel-to-visual mapping explicit and versioned.
  - Simulation fuel IDs and visual biome classes are not the same thing.
  - The mapping should live in repo-owned data, not hidden inside graph wiring.
- Use density, canopy, and burnability as visual controls, not as a second authority over fire behavior.
  - The simulation remains authoritative for fire-relevant semantics.
  - Unreal owns instancing, clustering, and presentation.

## Implementation Details

Expected repo-core additions or extensions:

- `include/wf/unreal_export.hpp`, `src/unreal_export.cpp`: vegetation export manifest fields and mask outputs
- `tools/wf_prepare_unreal_exports_main.cpp`: fuel and canopy mask emission
- `data/fixtures/unreal_vegetation_sample/`: tiny sample exports and expected outputs
- a repo-owned mapping file such as `data/fixtures/unreal_vegetation_sample/fuel_to_visual_biome.csv` before a more permanent data location is chosen

Expected Unreal-project additions:

- `ue_client/Source/WildfireUEWorldBuilderEditor/Private/WildfirePCGBuilder*.cpp`: graph setup and vegetation build automation
- `ue_client/Content/PCG/Graphs/`: repo-owned PCG graph assets
- `ue_client/Content/PCG/Data/`: mapping or parameter assets needed by the graphs
- `ue_client/Content/Foliage/` or equivalent repo-owned placeholder meshes and biome-set assets

Expected phase outputs:

- vegetation export manifest
- fuel-class masks
- canopy-cover or canopy-density masks
- optional burnability or treatment masks for visual filtering
- versioned fuel-to-visual mapping data
- deterministic editor-generated vegetation actors or instances

## Testing Strategy

- fixture-backed export digests for vegetation mask outputs
- headless editor smoke that builds vegetation from the exported masks and logs:
  - graph execution success
  - spawned instance counts by visual class
  - world bounds of generated content
- deterministic seed checks so repeated runs from the same fixture produce stable counts and categories
- alignment checks verifying vegetation stays inside the expected Landscape or tile bounds

## Recommended Future Focused Slices

- `unreal_vegetation_export_masks`: emit vegetation-facing masks and mapping data from normalized fuel and canopy inputs
- `unreal_pcg_baseline_graphs`: add repo-owned PCG graphs and deterministic editor-build automation
- `unreal_vegetation_smoke_validation`: verify stable spawn counts, class distribution, and bounds
- `unreal_pcg_biome_follow_on`: optional experimental extension after the baseline is validated

Current active focused plan for fire playback across PCG foliage:

- [`../../plans/2026-03-17_unreal_fire_representation_plan.md`](../../plans/2026-03-17_unreal_fire_representation_plan.md)

## Phase Exit Criteria

- the repo exports vegetation-facing data from the normalized landscape package family
- Unreal can build vegetation from that export data without manual graph editing as part of the acceptance path
- the mapping from sim fuel semantics to Unreal visual categories is explicit and versioned
- repeated builds from the same fixture produce stable results

## Documentation Updates

- update `docs/reference/unreal_client.md` when the repo owns PCG assets and vegetation build automation
- update `docs/reference/project_snapshot.md` when vegetation export and build are validated
- update `docs/roadmap/v2_unreal_world_pipeline.md` if the PCG versus PCG Biome boundary changes

## Official References

- https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-overview
- https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-generation-modes-in-unreal-engine
- https://dev.epicgames.com/documentation/en-us/unreal-engine/pcg-biome-core-and-sample-plugins-in-unreal-engine
