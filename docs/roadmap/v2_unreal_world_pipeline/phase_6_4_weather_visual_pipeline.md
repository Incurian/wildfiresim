# Phase 6.4 - Weather Visual Pipeline

## Overview

Phase 6.4 adds a bounded visual-weather layer to the Unreal world. The same normalized weather timeline family already used by the simulation should drive atmosphere, fog, cloud, wetness, and wind-facing visual cues in Unreal.

This phase should remain narrow. It is a visual adaptation layer, not a second weather model.

## Scope

Included:

- a versioned weather-visual export manifest derived from the normalized weather timeline family
- a bounded set of visual channels such as wind intensity, wind direction, precipitation intensity, wetness, haze or fog, and cloudiness
- a repo-owned Unreal runtime world subsystem or actor that consumes that manifest
- integration with global material parameters and standard environment components
- fixture-backed and headless validation of parameter playback

Deferred:

- high-end cinematic weather art direction
- Niagara-heavy precipitation or effects polish beyond the first bounded path
- time-of-day systems unrelated to the normalized weather package family
- dynamic vegetation response to weather beyond simple material or animation parameters

Excluded:

- a second provider ingest path inside Unreal
- a second weather solver inside Unreal
- atmospheric effects whose inputs cannot be traced back to the normalized weather timeline

## Design Decisions And Rationale

- Keep the visual channel set bounded and documented.
  - Weather visuals are notoriously easy to turn into opaque art tuning.
  - A small channel contract keeps the system debuggable and tied back to the sim inputs.
- Put runtime weather playback in a dedicated world module or subsystem, not in the bridge client.
  - The existing `WildfireUEClient` module should stay focused on transport and live fire overlays.
  - Weather playback is world-state logic and deserves a separate boundary.
- Drive global state through Material Parameter Collections and world actors first.
  - Epic's docs already support global material parameters plus fog and cloud components.
  - This is a better first fit than bespoke per-material or per-asset plumbing.
- Allow either local timeline replay or sim-time binding, but keep the source explicit.
  - Some validations will want fixed offline playback.
  - Live demos should still be able to track simulation time where appropriate.

## Implementation Details

Expected repo-core additions or extensions:

- `include/wf/unreal_export.hpp`, `src/unreal_export.cpp`: weather-visual manifest support
- `tools/wf_prepare_unreal_exports_main.cpp`: visual-weather export emission
- `data/fixtures/unreal_weather_visual_sample/`: small sample timeline and expected output
- `docs/reference/unreal_world_export_contract.md`: weather-visual schema

Expected Unreal-project additions:

- `ue_client/Source/WildfireUEWorldRuntime/WildfireUEWorldRuntime.Build.cs`: runtime world module definition
- `ue_client/Source/WildfireUEWorldRuntime/Private/`: visual-weather subsystem, actors, or timeline playback code
- `ue_client/Source/WildfireUEWorldRuntime/Public/`: world-runtime interfaces
- `ue_client/Content/Materials/MPC_WildfireWeather`: global material parameter collection asset
- `ue_client/Content/Blueprints/` or equivalent repo-owned world assets needed to bind fog, clouds, and weather playback

Expected phase outputs:

- weather-visual export manifest
- bounded weather-visual channel table
- runtime world weather driver
- repo-owned world assets using the weather channels for materials, fog, or cloud components

## Testing Strategy

- fixture-backed export digests for the visual-weather manifest
- headless Unreal smoke that loads a tiny world and logs parameter transitions for a short sample timeline
- assertions around:
  - material parameter updates
  - fog or cloud component property updates
  - channel-to-world mapping staying within documented bounds
- optional bridge-integrated smoke later, once sim-time coupling is ready

## Recommended Future Focused Slices

- `unreal_weather_visual_export_contract`: define the channel contract and emit the manifest from normalized weather inputs
- `unreal_weather_runtime_module`: add the runtime world module and weather playback subsystem
- `unreal_weather_visual_smoke`: validate weather-visual playback against a tiny sample timeline

## Phase Exit Criteria

- the repo exports a bounded weather-visual manifest from the same normalized weather timeline family used by the sim
- Unreal can consume that manifest through a repo-owned runtime world layer
- visual-weather updates are traceable back to documented channels rather than hidden art-only tuning
- the headless validation path can prove the playback logic without relying only on screenshots

## Documentation Updates

- update `docs/reference/unreal_client.md` when the repo gains a second runtime module or world playback layer
- update `docs/reference/project_snapshot.md` when weather visuals are validated
- update `docs/roadmap/v2_unreal_world_pipeline.md` if the channel contract or runtime module split changes

## Official References

- https://dev.epicgames.com/documentation/en-us/unreal-engine/material-parameter-collections-in-unreal-engine
- https://dev.epicgames.com/documentation/en-us/unreal-engine/exponential-height-fog-in-unreal-engine
- https://dev.epicgames.com/documentation/en-us/unreal-engine/volumetric-cloud-component-properties-in-unreal-engine
