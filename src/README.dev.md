# Engine Implementation Developer Notes

`src/` is the internal implementation layer for the public contracts in [`../include/wf/`](../include/wf).

## File Map

- `engine.cpp`: engine state ownership, command application, tile activation, front advancement, spotting, overlays, frame extraction
- `weather.cpp`: weather sampling and moisture-field updates
- `ingest.cpp`: runtime parsing and normalization of landscape and weather packages
- `scenario_prep.cpp`: offline vegetation/package preparation helpers
- `fuel.cpp`: compiled Scott/Burgan mirror and lookup behavior
- `geometry.cpp`: reusable geometry helpers
- `protocol.cpp`, `net.cpp`, `bridge.cpp`: protocol mapping and TCP bridge runtime
- `validation.cpp`: digest and benchmark-format support

## Invariants

- Match the semantics declared in the public headers.
- Preserve deterministic ordering where the current design depends on it: command application, active-tile rebuilds, spotting event generation, and summary/frame extraction.
- Keep the core engine authoritative; do not let tools, clients, or transport layers own fire state.
- Realtime cost matters. New fidelity logic needs a clear validation target and measured runtime impact.

## Editing Guidance

- Prefer fixing the lower-level cause instead of layering another tuning shim on top.
- Keep implementation-only helpers here rather than broadening the public API without need.
- If you touch spread, moisture, or spotting behavior, add targeted regression coverage in [`../tests/`](../tests) and note digest changes explicitly when they are intentional.

## Typical Validation

- `scripts\\test.ps1 -Configuration Debug`
- `scripts\\benchmark.ps1 -Configuration Debug -Scenario interactive_medium`
- `scripts\\smoke_demo.ps1 -Configuration Debug`
