# Wildfire Simulation Development Plan

This plan turns the current handover into an execution roadmap for `wildfiresim`.

It is intentionally performance-first. The project should chase accuracy where it buys materially better behavior per millisecond, but it should not drift into models that are structurally incompatible with realtime interaction over thousands of acres on consumer-grade hardware.

Each phase in this document is meant to become its own focused plan doc before implementation starts.

## 1. Scope Framing

### 1.1 Working Closed-Loop Target

For this project, the first meaningful milestone is not "perfect wildfire physics." It is a stable closed loop that is credible, fast, and easy to iterate on:

- a headless authoritative wildfire engine with reproducible runtime behavior
- a verified and documented fuel catalog instead of the current approximate stand-in
- reproducible landscape and weather ingest for real-world-style inputs
- a versioned bidirectional messaging surface for commands, acknowledgements, and frame updates
- a minimal Unreal client that can visualize the fire and submit a small set of interventions for demo and test purposes
- enough regression coverage, profiling, and instrumentation that model and performance changes can be judged with evidence

This closed-loop target is meant for engineering iteration, scenario experimentation, integration work, and demos. It is not the same thing as an operational fire-prediction system.

### 1.2 Realtime Guardrails

These principles should hold through every phase:

- protect realtime interaction before chasing additional fidelity
- keep the tiled raster plus active-band signed-distance architecture as the baseline unless a replacement proves both faster and more useful
- prefer offline preprocessing of landscape, weather, and catalog data over expensive runtime interpretation
- keep the core engine transport-agnostic; messaging and client layers should wrap the existing engine surfaces rather than invade them
- treat validation and benchmark tooling as first-class work, not cleanup
- prefer bounded, explicit approximations over "halfway to CFD" complexity
- make stochastic systems reproducible enough to test by controlling seeds, logging, or fixture setup
- keep the Unreal client lightweight and source-controlled; it is a validation and demo surface before it is a product surface

### 1.3 Explicit Non-Goals For The Realtime Path

The following are not appropriate targets for the realtime path unless the architecture changes radically:

- coupled atmosphere or plume-resolving CFD
- a full Nelson-class moisture solver at landscape scale in the interactive loop
- full ember-size-spectrum or plume-transport spotting physics
- sub-meter fidelity across thousands of acres on consumer hardware
- photorealistic Unreal presentation that compromises validation, messaging, or simulation iteration speed

Those can exist later only as separate offline or alternative backends. They should not quietly consume the core realtime roadmap.

### 1.4 Cross-Cutting Engineering Rules

Every detailed phase plan should pin:

- the performance budget it is trying to protect or improve
- the validation surface that will judge correctness
- the specific docs that must be updated if the slice lands
- the exact runtime or data assumptions being introduced

If a slice cannot state those clearly, it is not ready to implement.

## 2. Recommended Implementation Order At A Glance

Use this as the compressed execution order:

1. engineering guardrails and performance harness
2. verified fuel catalog and data provenance
3. landscape and weather ingest pipeline
4. messaging contract, bridge runtime, and reference client
5. minimal Unreal demo client
6. performance scaling and operational hardening
7. shared ingest-to-Unreal world pipeline
8. optional planning and ensemble backends
9. deferred fire-physics improvements, calibration, and validation

Historical focused-plan filenames preserve the original phase numbering that was active when those slices landed. The roadmap order below reflects the current priority order rather than retroactively renaming completed slice records.

## 3. Detailed Phases Through The First Stable Closed Loop

## Phase 0 - Engineering Guardrails And Performance Harness

### Objective

Create the foundation that makes later modeling work defensible: managed build entrypoints, automated regression seams, benchmark scenarios, deterministic-enough smoke paths, and basic runtime instrumentation.

### In Scope

- managed configure, build, test, and benchmark scripts
- initial unit and integration test structure
- deterministic or pinned-fixture regression seams for core outputs
- benchmark scenarios representing plausible acreage and intervention loads
- basic runtime counters and profiling hooks
- CI for configure/build/test on the primary local toolchain

### Why This Comes First

The current repo can build and run a demo, but it cannot yet measure whether a fidelity change improved behavior, regressed performance, or broke the command/frame surfaces. That must change before the model is deepened further.

### Exit Criteria

- the repo has a repeatable build/test/benchmark workflow
- at least one benchmark path captures performance before later phases land
- core outputs can be compared against pinned baselines or fixtures
- new model work has a stable place to attach validation

## Phase 1 - Verified Fuel Catalog And Data Provenance

### Objective

Replace the approximate FBFM40-compatible catalog with a verified standard source and document exactly what is adopted, transformed, or still approximated.

### In Scope

- verified standard fuel table ingestion or checked-in transcription
- explicit provenance for every adopted field
- compatibility mapping from landscape inputs to catalog IDs
- regression checks around spread-relevant parameter lookups
- docs updates describing what is now standard versus still heuristic

### Why This Matters

The handover explicitly identifies the approximate fuel catalog as the first major gap. Fixing it early improves model credibility without changing the overall realtime architecture.

### Exit Criteria

- the runtime uses a verified standard fuel table instead of the current approximate stand-in
- catalog provenance is documented and reproducible
- fuel lookup behavior is covered by targeted tests or fixtures
- the change is benchmarked to confirm it did not materially harm runtime

## Phase 2 - Landscape And Weather Ingest Pipeline

### Objective

Add reproducible importers for LANDFIRE-style landscapes and weather inputs so the engine can run on realistic data without turning the interactive loop into a data-wrangling layer.

### In Scope

- importers or preprocessors for fuel, topography, canopy, and burnable-mask rasters
- weather input ingestion into the existing timeline model
- resolution, cropping, normalization, and validation rules
- checked-in sample fixtures for importer validation
- documented mapping from source data into engine fields

### Performance Constraint

Heavy parsing, reprojection, and normalization should happen offline or at load time, not per-step inside the fire solver.

### Exit Criteria

- realistic landscape and weather inputs can be imported reproducibly
- importer output can be validated with checked-in sample data
- runtime execution still consumes engine-native structures without extra per-step ingest cost

### Follow-On Priority

The vegetation-scenario package builder is complete and documented in `../.archive/2026-03-16_phase2_vegetation_scenario_package_builder_plan.md`.

The next landed follow-up is the optional rasterio-backed raw GeoTIFF preprocessor documented in `../.archive/2026-03-16_phase2_geotiff_ingest_rasterio_plan.md`.

The next landed follow-up is the provider-specific LANDFIRE landscape adapter documented in `../.archive/2026-03-16_phase2_landfire_landscape_adapter_plan.md`.

The next landed follow-up is the raw-weather GeoTIFF preprocessing path documented in `../.archive/2026-03-16_phase2_weather_geotiff_preprocessing_plan.md`.

The next landed follow-up is the local LANDFIRE bundle autodiscovery path documented in `../.archive/2026-03-16_phase2_landfire_bundle_autodiscovery_plan.md`.

The next landed follow-up is the LFPS remote download automation path documented in `../.archive/2026-03-16_phase2_landfire_lfps_remote_download_plan.md`.

The next landed follow-up is the LFPS operational hardening path documented in `../.archive/2026-03-16_phase2_lfps_operational_hardening_plan.md`.

The next landed follow-up is the broader raster-weather operational adapter documented in `../.archive/2026-03-16_phase2_weather_raster_operational_adapter_plan.md`.

The next landed follow-up is the GRIB weather metadata adapter documented in `../.archive/2026-03-16_phase2_grib_weather_metadata_adapter_plan.md`.

The next landed follow-up is the GFS NOMADS weather download path documented in `../.archive/2026-03-16_phase2_weather_gfs_nomads_download_plan.md`.

The next landed follow-up is the GFS NOMADS cycle-discovery path documented in `../.archive/2026-03-16_phase2_weather_gfs_nomads_cycle_discovery_plan.md`.

The next landed follow-up is the HRRR NOMADS weather adapter path documented in `../.archive/2026-03-16_phase2_weather_hrrr_nomads_adapter_plan.md`.

The next remaining weather gap is broader provider coverage beyond the current GFS and HRRR seams. Live LFPS end-to-end submit smoke also still depends on a user-owned email address plus the external job queue.

## Phase 3 - Messaging Contract, Bridge Runtime, And Reference Client

### Objective

Turn the current transport-agnostic engine surfaces into a real bidirectional integration layer with explicit protocol behavior, observability, and a non-Unreal reference client for smoke and debugging.

### In Scope

- versioned message envelope and protocol semantics
- command submission, acknowledgement, rejection, and correlation IDs
- frame publication semantics, including latest-only or bounded-delivery behavior where appropriate
- bridge runtime that hosts the engine and exposes the protocol
- reference CLI or debug client for messaging smoke tests
- protocol logging and diagnostics

### Design Intent

This phase should wrap the existing engine seams:

- inbound commands continue to map to `submit(CommandPayload)`
- outbound updates continue to derive from `attachRealtimeSink(...)` or `buildFrameDelta(...)`

Do not invent a second authoritative control path if the current ones are sufficient.

### Exit Criteria

- an external client can connect, submit interventions, receive acknowledgements, and consume frame updates
- protocol errors are explicit and debuggable
- backpressure behavior is bounded and documented
- messaging can be tested without Unreal in the loop

## Phase 4 - Minimal Unreal Demo Client

### Objective

Deliver the smallest Unreal client that proves the end-to-end loop: connect, receive fire updates, render a usable scene, and send a small set of intervention commands back to the authoritative runtime.

### In Scope

- standalone Unreal project or client module owned by source
- connection/session plumbing for the phase-3 protocol
- lightweight visualization of the fire surface, active front, and optionally suppression overlays
- minimal operator input for ignite point/line and suppression commands
- basic debug HUD or logging for connection state, sim time, and command results
- a repeatable smoke path for demo and validation

### Performance Constraint

The client should remain a thin visualization and messaging surface:

- no local simulation authority
- no one-actor-per-cell design
- no product-grade content pipeline before the messaging and render loop are trustworthy

### Exit Criteria

- the Unreal client can participate in a live bidirectional demo
- commands submitted from Unreal visibly affect the authoritative simulation
- render and messaging health can be diagnosed from logs or minimal HUD output
- the smoke path is reproducible enough to use in regression checks

## Phase 5 - Performance Scaling And Operational Hardening

### Objective

Make the realtime path robust for larger scenarios, longer runs, and demo stability without losing control of determinism, observability, or integration quality.

### In Scope

- profiling and hotspot analysis
- memory-layout and data-movement cleanup
- selective parallelism only where it materially helps and remains testable
- large-domain or long-run stability checks
- frame-size and publish-frequency tuning
- operational diagnostics for runtime and client health

### Exit Criteria

- the project has evidence-backed performance tuning for its target envelope
- demo and smoke paths are stable across repeated runs
- the runtime and client surfaces have actionable diagnostics

## 4. Post-Closed-Loop Extensions

These should wait until the main realtime path is trustworthy.

## Phase 6 - Shared Ingest-To-Unreal World Pipeline

### Goal

Build the next Unreal-facing milestone on top of the same normalized ingest pipeline that already feeds the simulation.

The intent is to keep one data-preparation path, then derive both:

- simulation runtime packages
- Unreal world-building artifacts

### Intended Outputs

- terrain export derived from normalized elevation and landscape metadata
- vegetation and biome-driving masks derived from normalized fuel, canopy, and burnability data
- bounded weather-visual adaptation inputs derived from the same normalized weather timeline family used by the sim

### Architectural Rule

Do not let Unreal parse raw provider formats directly.

The desired shape is:

- provider or GIS source
- offline normalization
- versioned normalized package family
- simulation runtime plus Unreal export products

That keeps the wildfire engine authoritative and avoids long-term data drift between the sim and the Unreal level.

### Exit Criteria

- the same normalized landscape package family can drive both the sim and Unreal terrain generation
- the same normalized fuel and canopy package family can drive both the sim and Unreal vegetation or biome placement
- the same normalized weather timeline family can drive both the sim and a bounded Unreal visual-weather layer
- spatial alignment between the simulation grid and Unreal world is explicit and validated

### Reference

See [`v2_unreal_world_pipeline.md`](v2_unreal_world_pipeline.md) for the focused design direction.

Detailed phase planning for this program now lives here:

- [`v2_unreal_world_pipeline/phase_6_1_export_contract_and_world_builder_foundation.md`](v2_unreal_world_pipeline/phase_6_1_export_contract_and_world_builder_foundation.md)
- [`v2_unreal_world_pipeline/phase_6_2_terrain_landscape_pipeline.md`](v2_unreal_world_pipeline/phase_6_2_terrain_landscape_pipeline.md)
- [`v2_unreal_world_pipeline/phase_6_3_fuel_and_canopy_to_pcg_pipeline.md`](v2_unreal_world_pipeline/phase_6_3_fuel_and_canopy_to_pcg_pipeline.md)
- [`v2_unreal_world_pipeline/phase_6_4_weather_visual_pipeline.md`](v2_unreal_world_pipeline/phase_6_4_weather_visual_pipeline.md)
- [`v2_unreal_world_pipeline/phase_6_5_integrated_validation_and_demo.md`](v2_unreal_world_pipeline/phase_6_5_integrated_validation_and_demo.md)

## Phase 7 - Optional Planning And Ensemble Backends

### Goal

Add planning-oriented capabilities that may run slower or use different assumptions than the interactive path.

### Likely Additions

- ensemble or Monte Carlo execution for planning
- alternate backends such as MTT-style planning surfaces
- offline scenario sweeps and comparative analysis tooling
- higher-cost calibration or batch-validation runs

### Constraint

Do not let planning or offline backends pollute the core realtime execution path. They can share data formats and validation fixtures, but they should not force the live loop to pay their runtime cost.

## Phase 8 - Deferred Fire-Physics Improvements, Calibration, And Validation

### Objective

Defer additional fire-behavior-model changes until the data, integration, and operational surfaces are in place, then improve realism only where it still fits the realtime budget and has a clear validation target.

Completed bounded model slices such as terrain wind correction, active-tile-aware moisture, and gridded weather ingest remain part of the current runtime. This phase is only for further fire-physics work that has not landed yet.

### Candidate Work

- better suppression effectiveness tuning
- improved initial perimeter or ignition handling
- cleanup of remaining heuristic fuel/runtime extension fields where it materially improves behavior
- spotting rate and distance calibration against historical incidents
- historical-perimeter regression fixtures and case-study validation

### Constraint

Every fidelity upgrade in this phase must clear two gates:

- it improves behavior against a defined validation surface
- it does not break the interactive performance envelope the project is targeting

### Exit Criteria

- at least one major fidelity gap from the handover is reduced with evidence
- calibration assumptions are documented
- performance impact is measured, not guessed

## 5. Cross-Cutting Tracks

These are not single phases. They should continue across the roadmap.

### A. Validation And Scientific Confidence

Keep expanding:

- synthetic regression fixtures
- historical case-study comparisons
- protocol and client smoke coverage
- benchmark scenarios and runtime baselines

### B. Developer Ergonomics

Keep improving:

- managed scripts
- tooling around import, validation, and inspection
- handoff quality
- quick-start workflow docs

### C. Protocol Governance

Keep managing:

- message versioning
- compatibility policy
- command/result semantics
- logging and observability expectations

### D. Performance Discipline

Keep measuring:

- wall-clock runtime for representative scenarios
- active tile counts and memory pressure
- frame publication cost and bandwidth
- client render/update cost
- cost versus fidelity tradeoffs for each major model change

## 6. Practical Recommendation

Do not define success as "make the physics ever more complete."

Define success as:

- realistic-enough spread behavior for interactive engineering and demo use
- trusted validation and benchmark surfaces
- a good bidirectional messaging contract
- a thin but real Unreal demo client
- clear separation between the fast interactive path and any slower planning path

That closed loop is the leverage point. Once it exists, every later improvement has somewhere stable to land.

