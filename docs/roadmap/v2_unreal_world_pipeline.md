# V2 Unreal World Pipeline Program

## Goal

`v2` should keep one ingest pipeline and use it to feed both:

- the authoritative wildfire simulation
- Unreal world-building inputs derived from the same normalized terrain, fuel, canopy, and weather data

The governing rule remains simple:

- raw provider or GIS data is normalized once
- the normalized package family becomes the shared source of truth
- Unreal does not grow its own direct LFPS, LANDFIRE, GRIB, or raw-raster parsing path

## Why This Is The Right Next Step

`v1` proves the thin-client loop:

- connect to the bridge
- render live fire updates
- submit bounded operator commands

That was the correct first Unreal milestone, but the Unreal scene is still mostly disconnected from the same environmental package family that drives the simulation. `v2` closes that gap without changing simulation authority.

The target shape is:

`source data -> offline prep -> normalized package family -> sim runtime + Unreal export products`

## Research-Backed Constraints

The phased plan below is grounded in the current repo state plus official Unreal documentation.

### 1. Terrain Should Use The Landscape Import Path, Not A Custom Runtime Mesh Path

Epic's Landscape docs and API references give us the stable seam:

- Landscape heightmaps and layers already have supported import formats and an import/export workflow
- Landscape import has editor-side APIs and helpers rather than requiring manual UI-only work
- World Partition builder automation exists for headless editor workflows

Program implication:

- export Unreal-ready terrain artifacts from the normalized package family
- import them through repo-owned editor automation
- keep spatial alignment explicit and versioned

### 2. PCG Is The Baseline; PCG Biome Is A Follow-On, Not A Phase Gate

Epic's PCG docs support a broad world-building pipeline, including generation modes and runtime generation. Epic's PCG Biome docs explicitly describe the plugin as experimental.

Program implication:

- Phase 6.3 should baseline on plain PCG first
- vegetation generation should be deterministic and editor-baked before any runtime generation work
- PCG Biome can be an opt-in extension after the core fuel-to-vegetation path is working and measurable

### 3. Weather Visuals Should Stay Bounded And Global

Epic's Material Parameter Collection, Exponential Height Fog, and Volumetric Cloud docs support a bounded global-parameter model for atmosphere and material changes.

Program implication:

- expose a small visual-weather channel set
- drive those channels into world actors, fog, clouds, and materials
- do not build a second weather solver or provider ingest path inside Unreal

### 4. Unreal Needs Editor Automation And New Module Boundaries

The current repo-owned Unreal surface is a single thin runtime client. It does not yet have:

- an editor module for world building
- a runtime world package consumer separate from the bridge client
- repo-owned maps, PCG assets, or terrain assets

Program implication:

- add an editor-facing module for asset import and world build automation
- keep the current `WildfireUEClient` module focused on bridge transport and live fire overlays
- add a separate runtime world module only when world-state playback or weather visuals need it

## Program-Level Invariants

These rules should remain true through every `v2` phase:

- the wildfire engine remains the sole authority for fire state, arrival times, suppression overlays, and command application
- raw providers stay in the repo prep layer, not in Unreal
- the normalized package family stays inspectable without opening Unreal
- spatial transforms between simulation meters and Unreal centimeters stay explicit and reproducible
- Unreal world-building assets remain derived outputs, not a second source of truth
- editor-only build logic stays out of the thin runtime client module
- packaged Unreal validation is still separate from the initial `v2` acceptance gate unless explicitly promoted later

## Recommended Phase Sequence

Phase 6 breaks into five execution phases:

| Phase | Goal | Primary Outputs | Depends On |
| --- | --- | --- | --- |
| [6.1](v2_unreal_world_pipeline/phase_6_1_export_contract_and_world_builder_foundation.md) | Define the Unreal export contract and automation foundation | versioned Unreal export manifests, export tool surface, editor module scaffold, headless builder smoke | current normalized landscape and weather packages |
| [6.2](v2_unreal_world_pipeline/phase_6_2_terrain_landscape_pipeline.md) | Feed normalized terrain into Unreal Landscape with deterministic alignment | heightmap and layer exports, landscape import automation, repo-owned base world map | phase 6.1 |
| [6.3](v2_unreal_world_pipeline/phase_6_3_fuel_and_canopy_to_pcg_pipeline.md) | Turn normalized fuel and canopy data into Unreal vegetation inputs | vegetation masks, fuel-to-visual mapping, PCG graphs, deterministic spawn smoke | phase 6.2 |
| [6.4](v2_unreal_world_pipeline/phase_6_4_weather_visual_pipeline.md) | Drive bounded visual weather from the same normalized weather timeline family | weather-visual manifest, runtime world weather driver, atmosphere/material integration | phase 6.1, preferably 6.2 |
| [6.5](v2_unreal_world_pipeline/phase_6_5_integrated_validation_and_demo.md) | Bind the exports, world build, and bridge demo into a repeatable workflow | scenario bundle, managed scripts, end-to-end smoke path, docs | phases 6.1 through 6.4 |

## Practical Delivery Strategy

The safest order is:

1. land the export contract and editor automation first
2. prove terrain and spatial alignment before touching vegetation density or weather visuals
3. baseline vegetation on plain PCG with deterministic editor-time generation
4. add weather-driven visuals only after the level has stable terrain and vegetation anchors
5. close with an end-to-end scenario workflow and repeatable smoke path

This avoids a common failure mode where Unreal presentation work outruns the shared data contract and becomes impossible to validate.

## What This Program Should Not Quietly Become

`v2` should not sprawl into:

- direct provider parsing inside Unreal
- a second simulation authority inside Unreal
- large bespoke art-authoring workflows that bypass the normalized ingest package family
- runtime hierarchical PCG before the editor-baked baseline is trustworthy
- packaged-game release engineering unless that is separately promoted into scope

## Acceptance Gates For The Whole Program

`v2` should not be called complete until all of these are true:

- the repo can export Unreal world products from the same normalized landscape and weather inputs already used by the sim
- the exported terrain imports into Unreal Landscape with validated scale, origin, orientation, and bounds
- vegetation placement derives from normalized fuel and canopy data through a versioned mapping layer
- weather visuals consume the same normalized weather timeline family through a bounded visual channel contract
- the repo has a headless or otherwise repeatable Unreal world-build smoke path
- the same scenario can drive both the authoritative sim and the Unreal world without hidden hand edits

## Relationship To The Existing Unreal Client

The current `WildfireUEClient` remains useful and should not be discarded.

Its role after `v2` should be:

- runtime bridge transport
- operator input
- live fire overlay
- smoke validation for the authoritative loop

The new world-building work should add:

- an editor module for asset import and level assembly
- a runtime world module only where world-state playback or weather visuals need it

That split keeps the current client thin and avoids turning it into a catch-all Unreal subsystem.

## Next Step When Implementation Starts

When execution begins, start with [phase 6.1](v2_unreal_world_pipeline/phase_6_1_export_contract_and_world_builder_foundation.md). It defines the file contracts, module boundaries, and managed entrypoints that every later phase depends on.

## Official Research Inputs

Primary Unreal references used for this program:

- Landscape import and export:
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/importing-and-exporting-landscape-heightmaps-in-unreal-engine
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/creating-and-using-custom-heightmaps-and-layers-in-unreal-engine
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Landscape/ALandscapeProxy/Import
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Editor/LandscapeEditor/FLandscapeImportHelper
- Editor automation:
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/scripting-the-unreal-editor-using-python
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-builder-commandlet-reference
- PCG and vegetation:
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-overview
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-generation-modes-in-unreal-engine
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/pcg-biome-core-and-sample-plugins-in-unreal-engine
- Weather visuals:
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/material-parameter-collections-in-unreal-engine
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/exponential-height-fog-in-unreal-engine
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-cloud-component-properties-in-unreal-engine
