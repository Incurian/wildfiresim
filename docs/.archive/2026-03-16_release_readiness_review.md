## Overview

This review records the release-readiness findings surfaced by a full repo pass on March 16, 2026.

The goal was to answer one question:

- is the current repo ready to be called `v1`, or are there concrete cleanup issues that should be fixed first?

## Scope

### Included

- current baseline validation through the managed scripts
- review of the core engine/runtime surfaces
- review of the bridge/protocol surfaces
- review of the managed workflow and smoke surfaces for obvious drift

### Deferred

- new feature work
- broad roadmap reprioritization beyond recording the discovered issues
- packaged Unreal validation or other new validation surfaces

### Excluded

- fixing the issues recorded here

## Follow-Up Status

All four findings recorded below were remediated locally in the follow-up cleanup slice:

- [`docs/2026-03-16_release_readiness_cleanup_plan.md`](2026-03-16_release_readiness_cleanup_plan.md)

Managed validation is green after that remediation pass, so these findings no longer stand as unresolved blockers on their own.

## Validation Baseline

Validated locally from WSL through the Windows-first managed entrypoints:

- `scripts\test.ps1 -Configuration Debug`
- `scripts\ingest_smoke.ps1 -Configuration Debug`
- `scripts\protocol_smoke.ps1 -Configuration Debug`
- `scripts\smoke_demo.ps1 -Configuration Debug`

All four passed during this review.

## Findings

### 1. Engine reinitialization leaks prior queued commands

Severity: high

Evidence:

- [`src/engine.cpp`](../src/engine.cpp) `initializeEmpty()` resets most runtime fields but does not clear `command_queue_`
- [`include/wf/engine.hpp`](../include/wf/engine.hpp) still owns that queue as persistent engine state

Impact:

- reusing a `WildfireEngine` instance across scenarios can replay stale scheduled commands from the prior run

Resolution status:

- fixed locally by clearing `command_queue_` and resetting `next_command_sequence_` inside `initializeEmpty()`
- covered by an engine regression that verifies pending commands do not survive a reset boundary

### 2. `buildFrameDelta()` does not consume `applied_commands`

Severity: high

Evidence:

- [`src/engine.cpp`](../src/engine.cpp) copies `recently_applied_commands_` into the returned `FrameDelta`
- the same buffer is only cleared in the realtime-sink publish path, not in the pull-style path
- [`src/bridge.cpp`](../src/bridge.cpp) publishes frames from `buildFrameDelta(false)`

Impact:

- pull-style consumers and bridge clients can receive the same applied-command metadata repeatedly
- the buffer can grow without bound in long runs

Resolution status:

- fixed locally by making `buildFrameDelta()` consume `recently_applied_commands_` once per export
- a new `peekFrameDelta()` helper preserves non-consuming snapshots for digest and benchmark code
- covered by an engine regression that verifies a second frame export does not replay the same command metadata

### 3. Bridge sessions are not reclaimed until shutdown

Severity: medium

Evidence:

- [`src/bridge.cpp`](../src/bridge.cpp) appends each session to `sessions_`
- disconnected sessions mark themselves stopped and close their socket, but they are only joined and removed during `stop()`

Impact:

- a long-lived bridge with transient clients accumulates dead sessions and joinable thread objects

Resolution status:

- fixed locally by reaping disconnected sessions from the bridge accept and simulation loops
- bridge stats now expose `tracked_session_count` so reclamation can be asserted in tests

### 4. Idle runs with only future queued commands still advance in no-op timesteps

Severity: medium

Evidence:

- [`src/engine.cpp`](../src/engine.cpp) fast-forwards only when `command_queue_` is empty
- if the fire is idle and the next command is far in the future, `advanceTo()` still walks forward at normal timestep cadence

Impact:

- unnecessary runtime cost on a public API path
- avoidable idle-loop work for command-scheduled scenarios

Resolution status:

- fixed locally by fast-forwarding idle windows directly to the next scheduled command time or requested target time
- covered by an engine regression that verifies a future-command-only advance applies the command without taking solver timesteps

## Recommendation

The original recommendation was to avoid a `v1` tag until findings 1 and 2 were fixed, and to strongly consider fixing findings 3 and 4 in the same pass.

That cleanup pass is now complete locally, and the managed validation surfaces remain green. This review therefore no longer records unresolved cleanup blockers by itself; whether to call the repo `v1` is now a product decision rather than an open engineering defect from this pass.

## Cleanup Checklist

- [x] clear queued commands during engine reinitialization
- [x] define and implement consumptive semantics for `applied_commands` in the pull-style frame path
- [x] reclaim disconnected bridge sessions before runtime shutdown
- [x] fast-forward idle time when only future scheduled commands remain

## Documentation Updates

- [`AGENTS.md`](../AGENTS.md)
- [`docs/2026-03-16_release_readiness_cleanup_plan.md`](2026-03-16_release_readiness_cleanup_plan.md)
