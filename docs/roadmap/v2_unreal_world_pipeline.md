# V2 Unreal World Pipeline

## Goal

`v2` should keep one ingest pipeline and use it to feed both:

- the authoritative wildfire simulation
- Unreal world-building inputs derived from the same normalized terrain, fuel, canopy, and weather data

The key rule is simple:

- raw provider or GIS data is normalized once
- the normalized package becomes the shared source of truth
- Unreal does not grow its own direct LFPS, LANDFIRE, GRIB, or raw-raster parsing path

## Why This Is The Next Unreal Step

`v1` proves the thin-client loop:

- connect to the bridge
- render live fire updates
- submit bounded operator commands

That is the correct first milestone, but it still leaves the Unreal world mostly decoupled from the same environmental data that drives the simulation. `v2` closes that gap.

The intended result is that the same scenario package that drives the sim can also drive:

- Unreal Landscape terrain shape
- terrain-aware material masks and layers
- PCG or PCG Biome vegetation placement derived from fuel and canopy inputs
- bounded weather-driven visual state

## Shared Data Principle

The shared ingest shape should remain:

`source data -> offline prep -> normalized package(s) -> simulation runtime + Unreal export products`

That means:

- provider-specific adapters stay in the prep layer
- the simulation runtime still loads normalized manifests and timelines
- Unreal-facing export artifacts are generated from the same normalized package family

This avoids a long-term failure mode where the sim and Unreal each parse the same providers differently and drift out of sync.

## Terrain

Terrain should come from the same normalized landscape package already used by the sim.

Expected `v2` outputs:

- Unreal Landscape heightmap derived from normalized `elevation_m`
- optional Landscape layer masks derived from slope, burnability, or other normalized landscape fields
- scale and origin metadata so the Unreal level aligns spatially with the simulation grid

Design constraints:

- avoid a second terrain-authoring path that bypasses the sim ingest
- keep spatial transforms explicit and reproducible
- preserve a deterministic mapping from simulation grid space to Unreal world space

## Vegetation And Fuels

Fuel and canopy inputs should remain simulation-facing first, then drive Unreal vegetation as a downstream presentation layer.

Expected `v2` outputs:

- fuel- or vegetation-derived masks usable by PCG or PCG Biome
- canopy cover / canopy base / canopy bulk density derived channels where they help biome selection or vegetation density
- optional burnability and treatment masks for visualization and authoring control

Design constraints:

- Unreal vegetation placement must remain derived from normalized fuel and canopy truth
- do not let Unreal become the source of truth for vegetation classes that the sim does not know about
- keep the mapping from simulation-side fuel categories to Unreal-side biome logic explicit and versioned

The expected relationship is:

- simulation owns fire-relevant fuel semantics
- Unreal owns visual instancing, clustering, and presentation

## Weather Visuals

Weather should stay simulation-authoritative for physical inputs, but `v2` should expose a bounded visual adaptation layer for Unreal.

Expected `v2` visual channels:

- wind-driven motion intensity and direction
- cloud, fog, haze, or smoke-scene modulation
- precipitation visuals and wetness cues
- lighting or atmospheric changes tied to the weather timeline

Design constraints:

- Unreal visuals should be driven from the same normalized weather timeline family as the sim
- this is a visual adaptation layer, not a second weather solver
- keep the channel set bounded and documented so the visual state remains debuggable

## Recommended Export Shape

The cleanest direction is to add Unreal-facing outputs alongside the existing normalized runtime package family, not to replace it.

Likely package families:

- simulation landscape package for the runtime engine
- simulation weather package for the runtime engine
- Unreal terrain export package
- Unreal vegetation / biome export package
- Unreal weather-visual export package

These can be emitted by the same offline prep pipeline and versioned together per scenario.

## Validation Targets

`v2` should not be accepted on visual confidence alone.

Minimum validation targets:

- terrain export round-trips against known normalized elevation inputs
- Unreal level scale, offset, and orientation match the simulation grid
- vegetation / biome masks are reproducible from the same normalized fuel package
- weather-visual cues track the same timeline used by the simulation
- the shared package family is inspectable without opening Unreal

## Non-Goals

`v2` should not quietly expand into:

- raw provider parsing inside Unreal
- a second simulation authority inside Unreal
- photoreal worldbuilding that breaks determinism or reproducibility
- bespoke hand-authored terrain or biome data that drifts from the simulation package

## Implementation Sequence

Recommended order:

1. define a normalized Unreal export contract derived from existing landscape and weather packages
2. export terrain heightmap plus alignment metadata
3. export vegetation / biome masks for PCG or PCG Biome
4. add a bounded weather-visual export layer
5. validate Unreal world alignment against the simulation domain

## Relationship To Later Work

This `v2` direction should land before optional planning backends and before deeper fire-physics expansion if the product emphasis is the shared simulation-plus-world pipeline.

It strengthens the same closed loop instead of opening a second product branch.
