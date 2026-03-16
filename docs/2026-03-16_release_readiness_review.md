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

### 2. `buildFrameDelta()` does not consume `applied_commands`

Severity: high

Evidence:

- [`src/engine.cpp`](../src/engine.cpp) copies `recently_applied_commands_` into the returned `FrameDelta`
- the same buffer is only cleared in the realtime-sink publish path, not in the pull-style path
- [`src/bridge.cpp`](../src/bridge.cpp) publishes frames from `buildFrameDelta(false)`

Impact:

- pull-style consumers and bridge clients can receive the same applied-command metadata repeatedly
- the buffer can grow without bound in long runs

### 3. Bridge sessions are not reclaimed until shutdown

Severity: medium

Evidence:

- [`src/bridge.cpp`](../src/bridge.cpp) appends each session to `sessions_`
- disconnected sessions mark themselves stopped and close their socket, but they are only joined and removed during `stop()`

Impact:

- a long-lived bridge with transient clients accumulates dead sessions and joinable thread objects

### 4. Idle runs with only future queued commands still advance in no-op timesteps

Severity: medium

Evidence:

- [`src/engine.cpp`](../src/engine.cpp) fast-forwards only when `command_queue_` is empty
- if the fire is idle and the next command is far in the future, `advanceTo()` still walks forward at normal timestep cadence

Impact:

- unnecessary runtime cost on a public API path
- avoidable idle-loop work for command-scheduled scenarios

## Recommendation

Do not call the current repo `v1` until findings 1 and 2 are fixed.

Findings 3 and 4 are not as severe, but they are still strong candidates for the same release-readiness cleanup pass.

## Cleanup Checklist

- [ ] clear queued commands during engine reinitialization
- [ ] define and implement consumptive semantics for `applied_commands` in the pull-style frame path
- [ ] reclaim disconnected bridge sessions before runtime shutdown
- [ ] fast-forward idle time when only future scheduled commands remain

## Documentation Updates

- [`AGENTS.md`](../AGENTS.md)
