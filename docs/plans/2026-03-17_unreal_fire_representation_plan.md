# Unreal Fire Representation For PCG Foliage

## Overview

This plan defines how `v2` should visually represent moving wildfire state in Unreal once terrain and PCG vegetation exist. The core constraint is that the authoritative fire state already lives in the simulation. Unreal should not invent a second per-tree fire simulation just because vegetation is rendered through PCG as instanced static meshes.

The intended result is a layered representation:

- a continuous world-space fire field derived from the sim
- foliage materials and sparse runtime logic that react to that field
- capped hero effects for nearby burning trees and structures

That preserves scalability, keeps the visual state tied to the sim, and avoids a one-fire-actor-per-instance design that would collapse under dense foliage.

## Scope

Included:

- a visual fire-state model for PCG-generated foliage and terrain-aligned world assets
- a world-space fire field contract derived from authoritative sim outputs
- a foliage reaction model based on field sampling plus bounded per-instance traits
- a sparse hero-effect promotion model for nearby actively burning vegetation
- validation strategy and acceptance criteria for the visual system

Deferred:

- destruction-heavy tree collapse or fracture systems beyond a bounded optional hook
- ash accumulation, ember transport, or cinematic pyro polish
- runtime hierarchical PCG tied to live fire spread
- packaged-game performance tuning

Excluded:

- a second fire solver inside Unreal
- per-frame updates to every foliage instance across the whole map
- one fire actor, one Niagara system, or one light per tree
- making PCG Biome an acceptance dependency for fire playback

## Design Decisions And Rationale

- Use a continuous world-space fire field as the primary driver.
  - The sim already evolves fire as a spatial field rather than as discrete burning trees.
  - A world-aligned field maps naturally onto both terrain and foliage materials.
  - This scales much better than trying to push the full moving state into every PCG instance.
- Keep foliage mostly material-driven.
  - PCG trees are instanced static meshes, so the cheapest broad visual response is material sampling plus small per-instance trait inputs.
  - Materials can represent preheat, active flame bias, scorch, and post-burn charring without forcing CPU-side instance updates everywhere.
- Reserve per-instance custom data for slow-changing traits, not the whole moving fire state.
  - Good uses: species or biome class, random seed, torching bias, crown delay, collapse seed.
  - Bad use: trying to stream evolving fire intensity into every instance every frame.
- Add a sparse hero-effect layer near the camera or near the active front.
  - A small capped set of promoted burning trees can carry Niagara flames, smoke, lights, audio, or optional actor promotion.
  - The rest of the forest remains instanced and field-reactive.
- Keep all visual states traceable back to sim outputs.
  - Unreal should react to the authoritative fire field and persistent event signals.
  - It should not free-run independent ignition logic for vegetation.

## Proposed Runtime Model

### 1. Authoritative Fire Field

Expose a visual fire field aligned to the same world space as the Landscape and vegetation exports.

Recommended channels:

- `arrival_time_s`
- `active_intensity`
- `residual_heat`
- `consumed_fraction`
- optional `suppression_recentness` if visually useful later

Preferred Unreal representation:

- world-aligned texture or Runtime Virtual Texture for broad sampling
- bounded regional updates around the active front rather than full-world rewrites where possible

The field is the primary shared visual truth for terrain, decals, foliage materials, and hero-effect selection.

### 2. Foliage Reaction Layer

Each foliage instance should derive most of its state from:

- the sampled fire field at its world position
- its exported vegetation class or biome class
- per-instance custom data for slow traits

Recommended visual states:

- `unburned`
- `heating`
- `active_flame`
- `consumed`
- optional `collapsed`

Recommended instance-level traits:

- stable instance ID or deterministic seed
- vegetation or species class
- crown ignition delay
- torching multiplier
- collapse seed

Recommended outputs from the material layer:

- bark or leaf darkening
- emissive bias for active flame
- scorch and char masks
- wind modulation changes while burning
- wetness or burn-resistance bias if future weather visuals need it

### 3. Hero Effect Layer

Maintain a capped runtime set of promoted burning instances for expensive local effects.

Selection inputs:

- distance to camera
- proximity to active front
- field intensity
- biome or vegetation class
- existing active effect budget

Allowed hero effects:

- Niagara flames
- Niagara smoke
- local lighting where justified
- optional actor promotion for collapse or destruction

Important rule:

- the hero layer is decorative and event-driven
- losing a hero effect due to budget should not lose the underlying burn state, because the field and materials still represent it

## Spatial And LOD Strategy

Represent fire differently by distance:

- far field:
  - terrain fire front, burn masks, smoke volume cues
  - no per-tree hero effects
- mid field:
  - foliage material response to sampled field
  - occasional sparse flames
- near field:
  - promoted hero trees with Niagara or actor-backed effects

This keeps the visual language coherent without making the far forest prohibitively expensive.

## PCG-Specific Considerations

- PCG should own vegetation placement, not evolving fire state.
- The vegetation export step should emit stable data that lets the runtime find or classify instances consistently.
- If Unreal needs persistent per-tree events like collapse, store them in a sparse runtime map keyed by stable instance identity rather than mutating the entire PCG population.
- Plain PCG should be the baseline. PCG Biome may refine placement or clustering later, but the fire-representation model should not depend on it.

## Implementation Details

Expected repo-core work:

- extend the Unreal export contract with a fire-visual field package and metadata
- define the authoritative channel list and update cadence
- export fixture-backed sample fire-field snapshots or timelines for Unreal smoke coverage
- document the field-to-world alignment rules beside the Unreal export contract

Expected Unreal runtime work:

- add a world-runtime fire-visual subsystem separate from the thin bridge client
- implement world-space fire-field ingestion and update logic
- add foliage material functions that sample the fire field and per-instance custom data
- add a hero-effect manager that promotes a capped set of burning instances

Likely file/module boundaries once implementation starts:

- `include/wf/unreal_export.hpp`, `src/unreal_export.cpp`: fire-visual export contract
- `tools/wf_prepare_unreal_exports_main.cpp`: fire-field export or fixture emission
- `ue_client/Source/WildfireUEWorldRuntime/`: runtime fire-field playback and hero-effect manager
- `ue_client/Content/Materials/`: terrain and foliage material functions driven by fire-field channels
- `ue_client/Content/VFX/`: bounded Niagara assets for promoted hero trees

## Testing Strategy

- fixture-backed validation for fire-field export contents and spatial alignment
- headless Unreal smoke that proves:
  - fire-field asset or timeline load success
  - material parameter updates or sampled-state transitions
  - bounded hero-effect promotion under a known fixture
- deterministic checks for:
  - stable promoted-instance selection under fixed seed and camera path
  - no requirement to touch every foliage instance every frame
- integrated smoke later with the bridge overlay to verify the visual fire field remains aligned with the live sim front

## Acceptance Criteria

- Unreal can represent moving fire across dense PCG foliage without per-instance full-state updates
- the broad forest burn response is driven by a continuous fire field aligned to the sim
- per-instance custom data is limited to slow traits and persistent event hooks
- nearby burning trees can receive richer effects through a capped hero system
- the visual system degrades gracefully with distance and budget pressure

## Risks And Open Questions

- Stable instance identity for PCG-generated foliage needs to be pinned early if persistent collapse or hero promotion history matters across rebuilds.
- Runtime Virtual Texture versus another world-field representation should be decided with actual performance evidence once the terrain and vegetation phases exist.
- If live sim playback requires high-frequency field updates, the export/update cadence may need a decoupled visual smoothing path in Unreal.
- Nanite, Lumen, and foliage-rendering constraints may limit which hero effects are practical at scale and should be measured before the plan hardens into implementation.

## Implementation Checklist

- [ ] define the authoritative fire-field channel contract for Unreal visuals
- [ ] decide the initial Unreal-side field representation and update path
- [ ] define the foliage material state model and required per-instance traits
- [ ] define the hero-effect promotion policy and runtime budget limits
- [ ] add fixture-backed validation targets for field alignment and bounded effect selection
- [ ] update the `v2` roadmap docs if implementation chooses a different field representation or module split

## Documentation Updates

- update `docs/roadmap/v2_unreal_world_pipeline/phase_6_3_fuel_and_canopy_to_pcg_pipeline.md` with the chosen fire-representation approach once implementation starts
- update `docs/roadmap/v2_unreal_world_pipeline/phase_6_5_integrated_validation_and_demo.md` when end-to-end smoke includes foliage fire visuals
- add or update `docs/reference/unreal_world_export_contract.md` once the fire-field package is defined
- update `docs/reference/unreal_client.md` when the runtime world module and hero-effect system land

## Official References

- Instanced Static Mesh Component:
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/instanced-static-mesh-component-in-unreal-engine
- Runtime Virtual Texturing:
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/runtime-virtual-texturing-quick-start-in-unreal-engine
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-texturing-in-unreal-engine
- PCG:
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/procedural-content-generation-overview
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/using-pcg-generation-modes-in-unreal-engine
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/pcg-biome-core-and-sample-plugins-in-unreal-engine
- Niagara and mesh interaction:
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Plugins/Niagara/UNiagaraDataInterfaceRigidMeshCollisionQuery
- Foliage and lighting constraints:
  - https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine
