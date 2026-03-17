# Phase 6.5 - Integrated Validation And Demo Workflow

## Overview

Phase 6.5 turns the earlier `v2` phases into a real product workflow. By this point the repo should be able to export terrain, vegetation, and weather-visual data for Unreal. This phase binds those outputs into one scenario-level bring-up path and proves that the sim and Unreal world are driven from the same package family.

The goal is operational coherence:

- one scenario definition
- one managed prep path
- one Unreal world-build path
- one end-to-end smoke contract

## Scope

Included:

- a scenario-level manifest or bundle that ties sim packages and Unreal exports together
- managed scripts for export, Unreal world build, and end-to-end smoke
- a repo-owned demo world map or world configuration that exercises terrain, vegetation, weather visuals, and the live fire overlay together
- validation logs and output locations that make failures diagnosable
- final docs updates for the validated `v2` path

Deferred:

- packaged-game validation if it remains separate from the editor-target acceptance gate
- world-partition scale optimization beyond the first validated scenario shape
- destruction, burning vegetation transitions, or other fire-to-environment visual feedback loops

Excluded:

- changing the core simulation authority model
- hiding the workflow behind non-repo-owned editor state
- ad hoc scene edits that are not reproducible from the scenario bundle

## Design Decisions And Rationale

- Make the scenario bundle the top-level source of truth for `v2`.
  - Users should not have to manually match a sim manifest to a separate Unreal export directory.
  - The bundle should describe both sides clearly and traceably.
- Preserve the existing thin bridge client inside the end-to-end demo.
  - The world-building work should augment the current live fire overlay, not replace it.
- Keep the acceptance gate editor-target first.
  - The repo already has a validated editor-target smoke path.
  - Packaged-game validation can be promoted later, but it should not silently expand the first `v2` acceptance bar.
- Require a headless or scripted smoke path.
  - Manual demo confidence is useful but insufficient for a repo-owned acceptance gate.

## Implementation Details

Expected repo-core additions or extensions:

- `tools/wf_prepare_unreal_exports_main.cpp`: scenario-bundle support once individual export contracts exist
- `scripts/prepare_unreal_world.ps1`: managed export-and-build wrapper
- `scripts/smoke_unreal_world_pipeline.ps1`: end-to-end validation wrapper
- `data/fixtures/unreal_world_pipeline_sample/`: sample normalized inputs, expected exports, and expected logs
- `docs/guides/unreal_world_pipeline.md`: user-facing bring-up guide once the path is real

Expected Unreal-project additions:

- repo-owned demo world assets that combine:
  - Landscape
  - vegetation generation
  - weather playback
  - live bridge overlay
- any map or configuration assets needed to load those pieces consistently through editor automation

Expected phase outputs:

- scenario-level bundle manifest
- managed end-to-end prep and smoke entrypoints
- repo-owned demo world state derived from the shared package family
- reproducible logs showing success markers for terrain, vegetation, weather visuals, bridge connect, and live fire overlay

## Testing Strategy

- run the repo-side export toolchain from a checked-in fixture and confirm deterministic output digests
- run headless Unreal world-build smoke against that fixture and require success markers for:
  - terrain import
  - vegetation build
  - weather-visual initialization
  - bridge connection
  - live fire overlay
- validate that the scenario bundle stays inspectable from disk
- keep editor logs and repo-side logs under deterministic output directories

## Recommended Future Focused Slices

- `unreal_world_bundle_manifest`: define the top-level scenario bundle linking sim packages and Unreal exports
- `prepare_unreal_world_managed_scripts`: land managed entrypoints for world prep and smoke
- `unreal_world_pipeline_end_to_end_smoke`: prove the full shared scenario workflow from checked-in fixtures
- `unreal_packaged_validation_follow_on`: separate future slice if packaged-game validation becomes a `v2` requirement

## Phase Exit Criteria

- one scenario bundle can drive both the sim runtime and Unreal world build
- the repo has managed scripts for the end-to-end workflow
- the headless smoke path validates the shared world pipeline without hidden manual steps
- the current live fire bridge overlay remains functional on top of the imported world

## Documentation Updates

- update `README.md` if the end-to-end `v2` workflow becomes a front-page surface
- add `docs/guides/unreal_world_pipeline.md` when the path is real
- update `docs/reference/unreal_client.md` and `docs/reference/project_snapshot.md`
- update `docs/roadmap/wildfire_sim_development_plan.md` when this phase lands or its gate changes

## Official References

- https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-builder-commandlet-reference
- https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python
