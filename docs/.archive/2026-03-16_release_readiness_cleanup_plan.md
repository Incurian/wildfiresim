## Overview

Close the four concrete cleanup items from the March 16, 2026 release-readiness review so the repo can be reconsidered for a `v1` tag.

## Scope

### Included

- clear queued commands during engine reinitialization
- make exported `applied_commands` edge-triggered instead of replaying forever
- reclaim disconnected bridge sessions before runtime shutdown
- fast-forward idle engine time when only future scheduled commands remain
- add regression coverage for the corrected behavior

### Deferred

- any new feature work outside the four recorded issues
- broader bridge behavior changes beyond disconnected-session cleanup
- any additional roadmap work after these blockers are closed

### Excluded

- packaged Unreal validation
- broader weather/LANDFIRE follow-on work
- deferred calibration or planning features

## Design Decisions And Rationale

### Engine reset should fully reset scheduling state

`initializeEmpty()` is the reset boundary for a reused engine instance. It should clear pending commands and reset command sequencing along with the other transient runtime fields.

### Frame command metadata should be edge-triggered

`applied_commands` is event-like synchronization data, not durable scenario state. The runtime frame-export path should therefore consume it once per export instead of replaying stale command labels forever.

To preserve deterministic validation without depending on that consumptive behavior, the cleanup will add a non-consuming snapshot helper for internal validation code.

### Bridge cleanup should be symmetric and non-invasive

Disconnected sessions should be removed by the long-lived bridge threads rather than by the session thread itself. That avoids self-join hazards while still reclaiming dead threads during normal runtime operation.

### Idle future-command windows should fast-forward

When there is no active fire and no overlay decay work, the engine should jump directly to the next scheduled command time or the requested target time instead of stepping through empty intervals.

## Implementation Details

Touched implementation surfaces:

- engine API and runtime:
  - [`include/wf/engine.hpp`](../include/wf/engine.hpp)
  - [`src/engine.cpp`](../src/engine.cpp)
- bridge runtime:
  - [`include/wf/bridge.hpp`](../include/wf/bridge.hpp)
  - [`src/bridge.cpp`](../src/bridge.cpp)
- validation helpers:
  - [`src/validation.cpp`](../src/validation.cpp)
- benchmark and smoke-facing determinism helpers:
  - [`tools/wf_benchmark_main.cpp`](../tools/wf_benchmark_main.cpp)
- regression coverage:
  - [`tests/test_engine_smoke.cpp`](../tests/test_engine_smoke.cpp)
  - [`tests/test_protocol.cpp`](../tests/test_protocol.cpp)
- docs and handoff:
  - [`AGENTS.md`](../AGENTS.md)
  - [`docs/2026-03-16_release_readiness_review.md`](2026-03-16_release_readiness_review.md)
  - [`docs/messaging_protocol.md`](messaging_protocol.md)
  - [`CODEX_HANDOVER.md`](../CODEX_HANDOVER.md)

## Testing Strategy

- keep Windows-output validation sequential so `wildfire_tests.exe` is not contended during rebuilds
- `scripts\test.ps1 -Configuration Debug`
- `scripts\ingest_smoke.ps1 -Configuration Debug`
- `scripts\protocol_smoke.ps1 -Configuration Debug`
- `scripts\smoke_demo.ps1 -Configuration Debug`
- add focused regression tests for:
  - engine reset clearing scheduled commands
  - one-shot `applied_commands` export behavior
  - bridge session reclamation
  - idle future-command fast-forward behavior

## Current Status

The four recorded cleanup items are now implemented locally.

- `initializeEmpty()` clears queued commands and resets command sequencing
- `buildFrameDelta()` consumes `applied_commands` once per export, while `peekFrameDelta()` preserves non-consuming snapshots for validation and benchmarks
- bridge accept/simulation loops reclaim disconnected sessions during normal runtime operation
- idle runs with only future queued commands fast-forward to the next command time instead of stepping through empty intervals

## Implementation Checklist

- [x] update `AGENTS.md` current workstream and handoff to point at this cleanup slice
- [x] clear command queue and reset command sequencing in engine reinitialization
- [x] implement consumptive frame export for `applied_commands`
- [x] preserve non-consuming frame snapshot access for validation/digest code
- [x] reclaim disconnected bridge sessions during normal runtime operation
- [x] fast-forward idle time to the next scheduled command when no active work exists
- [x] add regression coverage for the four fixes
- [x] rerun managed validation
- [x] update the release-readiness review status

## Validation Evidence

Validated locally from WSL through the Windows-first managed entrypoints after the cleanup landed:

- `scripts\build.ps1 -Configuration Debug`
- `scripts\test.ps1 -Configuration Debug`
- `scripts\ingest_smoke.ps1 -Configuration Debug`
- `scripts\protocol_smoke.ps1 -Configuration Debug`
- `scripts\smoke_demo.ps1 -Configuration Debug`

## Documentation Updates

- [`AGENTS.md`](../AGENTS.md)
- [`docs/2026-03-16_release_readiness_review.md`](2026-03-16_release_readiness_review.md)
- [`docs/messaging_protocol.md`](messaging_protocol.md)
- [`CODEX_HANDOVER.md`](../CODEX_HANDOVER.md)
