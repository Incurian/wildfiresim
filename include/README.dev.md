# Public API Developer Notes

This module defines the headers that other repo modules and external callers are expected to include.

## Layout

- `wf/types.hpp`, `wf/grid.hpp`, `wf/geometry.hpp`: foundational math and grid types
- `wf/fuel.hpp`, `wf/weather.hpp`, `wf/commands.hpp`: domain inputs and model-facing state
- `wf/engine.hpp`, `wf/snapshot.hpp`, `wf/streaming.hpp`: core runtime contract
- `wf/ingest.hpp`, `wf/scenario_prep.hpp`: load-time ingest and offline prep seams
- `wf/protocol.hpp`, `wf/net.hpp`, `wf/bridge.hpp`: bridge and transport surfaces
- `wf/validation.hpp`: deterministic comparison helpers

## Conventions

- Keep these headers transport-agnostic unless they are explicitly in the protocol or bridge area.
- Keep static landscape inputs, dynamic engine fields, and transient helper concepts separate.
- Prefer explicit unit-bearing names when the quantity is not obvious.
- Avoid leaking implementation-only details that belong in [`../src/`](../src).

## When Editing This Module

- If a public contract changes, update the matching docs in [`../README.md`](../README.md), [`../docs/reference/CODEX_HANDOVER.md`](../docs/reference/CODEX_HANDOVER.md), and any focused contract docs that describe that surface.
- Add or update tests that exercise the new public behavior through the real API rather than only through internals.
- Preserve the current core seams: `submit(...)`, `attachRealtimeSink(...)`, and `buildFrameDelta(...)`.

## Typical Validation

- `scripts\\test.ps1 -Configuration Debug`
- `scripts\\protocol_smoke.ps1 -Configuration Debug` for bridge/protocol-facing changes
- `scripts\\ingest_smoke.ps1 -Configuration Debug` for ingest contract changes
