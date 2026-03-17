# V2 Unreal World Pipeline Roadmap Plan

## Overview

This slice records the intended `v2` direction where the same normalized ingest pipeline feeds both:

- the authoritative wildfire simulation runtime
- Unreal world-building artifacts for terrain, vegetation, and weather-driven visuals

The goal is to make this direction explicit in the roadmap and Unreal-facing docs before implementation starts.

## Scope

Included:

- a focused `v2` roadmap doc for the shared ingest-to-Unreal world pipeline
- a main-roadmap update that positions this work after the current `v1` closed loop
- doc-index and Unreal workflow updates that point at the new roadmap

Deferred:

- implementation of Unreal-facing export packages
- changes to the current ingest tools
- changes to the runtime engine or protocol

Excluded:

- any code changes outside documentation

## Design Decisions And Rationale

- preserve one ingest pipeline and branch only after normalization
- keep the wildfire engine as the only simulation authority
- treat Unreal terrain, vegetation, and weather visuals as downstream consumers of normalized packages, not as separate provider parsers
- place this work after the validated `v1` closed loop and before optional planning backends

## Implementation Details

- add `docs/roadmap/v2_unreal_world_pipeline.md`
- update `docs/roadmap/wildfire_sim_development_plan.md`
- update `docs/README.md`
- update `docs/reference/unreal_client.md`
- optionally refresh `docs/reference/project_snapshot.md` if a note is useful for continuity

## Testing Strategy

- `git diff --check`
- verify the new roadmap links are reachable from the docs index and Unreal workflow doc

## Validation Evidence

- `git diff --check`
- docs index now points at `docs/roadmap/v2_unreal_world_pipeline.md`
- the main roadmap now includes the shared ingest-to-Unreal world pipeline as an explicit post-`v1` phase
- the Unreal workflow doc now records the `v2` direction and links back to the focused roadmap

## Implementation Checklist

- [x] add the focused `v2` roadmap doc
- [x] thread the new phase into the main development roadmap
- [x] update doc indexes and Unreal workflow references
- [x] validate doc hygiene
- [x] archive this plan after completion

## Documentation Updates

- define the `v2` terrain / vegetation / weather-visual direction as explicit roadmap scope
- clarify that Unreal should consume normalized packages, not raw provider data
