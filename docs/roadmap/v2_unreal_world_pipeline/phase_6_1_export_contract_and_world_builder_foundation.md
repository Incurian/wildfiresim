# Phase 6.1 - Unreal Export Contract And World Builder Foundation

## Overview

Phase 6.1 defines the contract and tooling boundary that every later `v2` slice depends on. The current repo already has a normalized landscape and weather package family for the simulation. This phase adds the parallel Unreal-facing export family and the Unreal editor automation seam needed to consume it.

The purpose is not visual polish yet. The purpose is to remove ambiguity about ownership:

- repo prep tools own provider parsing and Unreal export generation
- Unreal editor automation owns asset import and level assembly
- the existing `WildfireUEClient` runtime module stays focused on bridge transport and live fire visualization

## Scope

Included:

- versioned Unreal export manifests derived from the existing normalized landscape and weather packages
- a repo-owned export tool surface and managed script wrapper
- an editor-only Unreal module for world build automation
- a minimal headless world-builder smoke path
- fixture-backed export samples and contract documentation

Deferred:

- actual Landscape import logic beyond a tiny proof path
- PCG graphs and vegetation placement
- weather visual playback
- packaged-game validation

Excluded:

- direct provider parsing inside Unreal
- replacing the current bridge client architecture
- art-driven hand assembly as an acceptance path

## Design Decisions And Rationale

- Add a parallel Unreal export contract instead of mutating the runtime ingest contract.
  - The current runtime manifests are simulation-facing and already validated.
  - Unreal needs extra metadata for asset import, coordinate transforms, and editor assembly.
  - A sibling export contract keeps those concerns explicit without polluting the runtime ingest seam.
- Keep the export generator in the repo core, not in `ue_client/`.
  - The shared source of truth remains the normalized package family.
  - This avoids Unreal becoming a second parser for provider or GIS data.
- Add an editor module before expanding the runtime module.
  - Landscape import, PCG graph creation, and asset assembly are editor concerns.
  - The current `WildfireUEClient` module should remain thin and bridge-focused.
- Make the first automation path headless and scriptable.
  - Manual import through the editor UI is too fragile for a repo acceptance gate.
  - Epic's editor scripting and builder-commandlet docs make automated editor flows a stable target.

## Implementation Details

Expected core-repo additions:

- `include/wf/unreal_export.hpp`: versioned Unreal export manifest types and serialization helpers
- `src/unreal_export.cpp`: export contract writing and shared artifact helpers
- `tools/wf_prepare_unreal_exports_main.cpp`: repo-owned export CLI
- `scripts/prepare_unreal_exports.ps1`: managed wrapper for the export CLI
- `data/fixtures/unreal_export_sample/`: tiny normalized-input fixture plus expected export outputs
- `docs/reference/unreal_world_export_contract.md`: stable description of the export package family

Expected Unreal-project additions:

- `ue_client/Source/WildfireUEWorldBuilderEditor/WildfireUEWorldBuilderEditor.Build.cs`: editor-only module definition
- `ue_client/Source/WildfireUEWorldBuilderEditor/Private/`: headless import and world-build code
- `ue_client/Source/WildfireUEWorldBuilderEditor/Public/`: editor automation interfaces where needed
- `ue_client/Config/DefaultEditor.ini`: builder defaults if the automation path needs repo-owned settings
- `scripts/smoke_unreal_world_builder.ps1`: managed headless smoke wrapper

Expected contract outputs from this phase:

- `unreal_export.manifest`
- `terrain/` subtree reserved for heightmap, layers, and alignment metadata
- `vegetation/` subtree reserved for future mask exports
- `weather_visual/` subtree reserved for future visual-weather exports
- explicit scenario ID and versioning fields tying the Unreal exports back to the normalized sim packages

## Testing Strategy

- add repo-owned fixture coverage for export manifest generation and artifact naming
- validate export determinism by digesting the emitted files from a checked-in tiny fixture
- build the Unreal editor target through the managed script path with the new editor module enabled
- run a headless world-builder smoke path that loads the project, reads a tiny export manifest, and logs a successful no-op or placeholder build marker
- require the export package to remain inspectable from disk without opening Unreal

## Recommended Future Focused Slices

- `unreal_export_contract_and_fixtures`: land the core export manifest types, tool, fixture, and docs
- `unreal_world_builder_editor_module`: add the editor module scaffold and managed smoke entrypoint
- `unreal_export_smoke_validation`: prove the headless builder can load a manifest and report deterministic markers

## Phase Exit Criteria

- a versioned Unreal export contract exists beside the current normalized runtime package family
- the repo has a managed script that emits Unreal export artifacts from normalized inputs
- the Unreal project has a repo-owned editor automation module
- the repo has a headless smoke path for that module
- no later phase is forced to invent file naming, versioning, or module boundaries ad hoc

## Documentation Updates

- update `docs/reference/unreal_client.md` with the new module split and automation seam
- add `docs/reference/unreal_world_export_contract.md`
- update `docs/roadmap/v2_unreal_world_pipeline.md` if the contract or module boundaries change
- update `scripts/README.md` when the new managed entrypoint lands

## Official References

- https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python
- https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-builder-commandlet-reference
- https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Landscape/ALandscapeProxy/Import
- https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Editor/LandscapeEditor/FLandscapeImportHelper
