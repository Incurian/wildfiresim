# Phase 0 Engineering Guardrails And Performance Harness Plan

## Overview

This slice turns the original demo-only repo into a workspace with real engineering guardrails. The engine already ran, but there was no managed workflow, no automated regression layer, no benchmark surface, and no CI. That made every future model or messaging change harder to judge.

The purpose of this phase was to create the minimum validation and performance discipline needed for the rest of the roadmap. It was intentionally not a model-fidelity phase. The result is a reproducible Phase 0 baseline that can now judge later changes against tests, state digests, smoke runs, and named benchmark scenarios.

## Scope

Included:

- managed configure, build, test, smoke, and benchmark entrypoints
- CTest-backed unit and integration coverage for the current engine baseline
- deterministic or pinned-fixture regression seams for engine outputs
- a benchmark runner with representative synthetic acreage and intervention scenarios
- lightweight runtime metrics or profiling hooks suitable for benchmark reporting
- baseline CI for configure/build/test on the primary toolchain
- docs updates for the new workflow and validation expectations

Deferred:

- verified standard fuel catalog replacement
- LANDFIRE-style ingest and external data pipelines
- production messaging/runtime bridge work
- Unreal client work
- historical-incident calibration
- large-scale performance tuning beyond the benchmark hooks needed to measure it

Excluded:

- changes to the core fire-spread architecture
- new scientific fidelity features
- productized visualization or UI work
- alternative planning or ensemble backends

## Design Decisions And Rationale

- Use repo-owned managed scripts plus CMake/CTest rather than ad hoc commands so local and CI workflows share the same entrypoints.
- Keep Phase 0 dependency-light. Prefer repo-owned test helpers and utilities over introducing heavyweight external test infrastructure during bootstrap.
- Add a dedicated benchmark surface rather than treating the demo as the performance harness. The demo remains a smoke path; the benchmark runner emits stable, parseable metrics.
- Use synthetic, checked-in benchmark and regression fixtures first. Historical validation matters, but it belongs in later phases once the harness exists.
- Record both correctness-facing outputs and performance-facing outputs. Summary metrics alone are not enough to catch all regressions, and wall-clock time alone is not enough to judge model behavior.
- Keep profiling hooks lightweight and opt-in so the benchmark path can measure the default runtime surface without paying constant instrumentation overhead.
- Preserve the current transport-agnostic engine boundary. Validation and benchmark tooling consume the engine through its existing APIs rather than introducing a second control surface.

## Implementation Details

- `CMakeLists.txt`: enables testing, adds validation support code, and wires the benchmark and test targets
- `CMakePresets.json`: adds the Visual Studio 2022 presets used by local workflows and CI
- `scripts/Resolve-VisualStudioTools.ps1`, `scripts/configure.ps1`, `scripts/build.ps1`, `scripts/test.ps1`, `scripts/smoke_demo.ps1`, `scripts/benchmark.ps1`: managed repo entrypoints using Visual Studio's bundled CMake/CTest
- `include/wf/validation.hpp`, `src/validation.cpp`: state-digest and benchmark-report helpers
- `tools/wf_benchmark_main.cpp`: benchmark runner with listable named scenarios and repeat support
- `tools/wf_benchmark_scenarios.hpp`, `tools/wf_benchmark_scenarios.cpp`: reusable benchmark scenarios built from synthetic fixtures
- `tests/test_harness.hpp`, `tests/test_main.cpp`: minimal repo-owned test harness
- `tests/test_geometry.cpp`, `tests/test_weather.cpp`, `tests/test_fuel_catalog.cpp`, `tests/test_engine_smoke.cpp`, `tests/test_validation.cpp`: initial unit/integration coverage
- `tests/support/wf_fixture_builders.hpp`, `tests/support/wf_fixture_builders.cpp`: shared synthetic landscape, weather, ignition, and intervention setup
- `.github/workflows/windows-cmake.yml`: configure/build/test workflow for the primary Windows toolchain
- `.gitignore`, `README.md`, `docs/toolchain_and_determinism.md`, `AGENTS.md`: workflow, baseline, and continuity updates

## Testing Strategy

- use the managed configure and build entrypoints on the primary local toolchain
- use the managed test entrypoint and require CTest to pass
- use the managed smoke path to confirm the current example still builds and executes
- use the managed benchmark entrypoint against the named checked-in scenarios
- capture for each benchmark:
  - wall-clock runtime
  - simulated time reached
  - active tile counts and front size summary
  - burned-area and burning/burned cell summary
  - a state digest for future comparisons
- keep CI focused on configure/build/test; leave heavier benchmark paths to local validation for now

## Current Status

- completed locally on March 15, 2026
- managed scripts, CTest wiring, fixture builders, validation helpers, benchmark runner, CI workflow, and docs are all in place
- the phase is now a validated baseline rather than a proposal

## Validation Evidence

Validated locally with:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug
```

Observed benchmark snapshot in this environment:

- `small_smoke`: about `1269.75 ms`, digest `e52444b0a946b6be`
- `interactive_medium`: about `12552.47 ms`, digest `76c2aa1227d8d647`
- `acreage_stress`: about `28757.31 ms`, digest `eb1bd95634ff4628`

## Implementation Checklist

- [x] Create the focused Phase 0 plan
- [x] Add managed configure, build, test, smoke, and benchmark entrypoints
- [x] Add CTest wiring and initial repo-owned unit/integration coverage
- [x] Add reusable synthetic fixture builders for tests and benchmarks
- [x] Add lightweight validation and benchmark reporting helpers
- [x] Add a dedicated benchmark runner with representative scenarios
- [x] Add baseline CI for configure/build/test
- [x] Record baseline benchmark results and validation expectations in repo docs
- [x] Update AGENTS handoff when the slice lands

## Documentation Updates

- `README.md` now documents the managed workflow and benchmark entrypoints
- `AGENTS.md` now points to the validated Phase 0 baseline and next gate
- `docs/toolchain_and_determinism.md` now records the MSVC/CMake workflow and benchmark snapshot
- the next roadmap move should be a focused Phase 1 plan for the verified fuel catalog
