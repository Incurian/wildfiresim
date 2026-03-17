# Phase 6 Benchmark Repeat Summary Plan

## Overview

The current benchmark tool can repeat runs, but it only prints one line per pass. After the rejected spotting-candidate experiment, the next useful performance slice is to add repeat summaries and digest-consistency checks so hotspot decisions are based on stable min/avg/max data instead of one-off samples.

## Scope

Included:

- aggregate repeated benchmark passes per scenario in `wildfire_benchmark`
- report min, avg, and max wall-clock across repeats
- assert or fail when repeated deterministic runs disagree on digest
- keep the existing single-pass output intact

Deferred:

- engine-internal phase timing instrumentation
- CSV/JSON benchmark export
- benchmark scenario redesign

Excluded:

- changes to core spread, spotting, or overlay behavior
- CI workflow changes
- Unreal, bridge, or ingest changes

## Design Decisions And Rationale

- Keep the existing per-pass lines so current scripts stay readable and backwards compatible.
- Add a summary line only when `--repeat > 1`.
- Treat digest drift across identical repeats as a benchmark failure, because that indicates determinism broke.
- Add a checkpoint/commit item because this slice improves the repo’s performance decision workflow.

## Implementation Details

- `tools/wf_benchmark_main.cpp`: accumulate repeat stats, print summary output, and fail on digest mismatch
- `docs/2026-03-15_phase6_benchmark_repeat_summary_plan.md`: keep checklist and evidence current
- `AGENTS.md`, `README.md`, `docs/toolchain_and_determinism.md`: update if the slice lands

## Testing Strategy

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 3`

## Current Status

- the spotting candidate scan slice was evaluated and rejected
- this benchmark repeat summary slice is implemented and validated locally
- the next step after recording this slice is a more detailed phase-timing instrumentation pass

## Implementation Checklist

- [x] Create the focused plan and record it in `AGENTS.md`
- [x] Add repeat aggregation and summary output
- [x] Fail on digest drift across repeated deterministic runs
- [x] Run build, test, and benchmark validation
- [x] Record measured output in docs
- [x] Create a post-validation checkpoint commit for the completed slice

## Documentation Updates

- update `AGENTS.md` workstream and handoff status
- update `README.md` if benchmark usage changes materially
- update `docs/toolchain_and_determinism.md` if the new summary output becomes the preferred comparison format

## Validation Evidence

- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug -Scenario interactive_medium -Repeat 3`
- summary output:
  - `BENCHMARK_SUMMARY scenario=interactive_medium repeat=3 wall_ms_min=12140.94 wall_ms_avg=12179.22 wall_ms_max=12217.21 digest=d47c2039e4d8e966`

## Outcome

- repeated benchmark passes now end with a single summary line that reports min, avg, and max wall-clock for the scenario
- `wildfire_benchmark` now fails fast if identical repeated runs disagree on digest
- the performance workflow now has a repo-owned way to reject noisy or ambiguous optimizations without inventing ad hoc shell math around the benchmark output
