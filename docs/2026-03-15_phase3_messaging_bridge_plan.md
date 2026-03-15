# Phase 3 Messaging Contract And Bridge Runtime Plan

## Overview

This slice turns the engine's existing transport-agnostic seams into a real bidirectional integration layer. The target is a versioned message contract, a repo-owned bridge runtime that hosts the authoritative engine, a reference CLI client for smoke and debugging, and a managed protocol smoke path that works without Unreal.

This phase stays intentionally narrow. It does not attempt authentication, durable persistence, production deployment topology, or the Unreal client itself. It exists to prove that external clients can connect, submit interventions, receive explicit acknowledgements, and consume bounded frame updates through a documented protocol.

## Scope

Included:

- define a versioned message envelope and protocol semantics
- implement a repo-owned codec for the chosen message format
- support `hello`, `welcome`, `attach`, `ping`, `pong`, command submit, command ack, protocol error, and frame-update flows
- implement bounded latest-only frame delivery semantics so slow clients do not stall the sim loop
- implement a bridge runtime that hosts the authoritative engine and exposes the protocol over TCP
- add a reference CLI client for smoke tests and debugging
- add protocol-focused tests and a managed smoke script
- document the protocol, delivery semantics, and current limitations

Deferred:

- authentication, encryption, or multi-tenant session management
- durable replay logs or persistence-backed event sourcing
- richer client subscription filtering beyond the first bounded frame stream
- protocol compression or binary wire formats
- Unreal-specific rendering or interaction work

Excluded:

- local simulation authority in clients
- a second authoritative control path that bypasses `submit(...)`
- production deployment, service discovery, or cloud runtime concerns
- packaged Unreal validation

## Design Decisions And Rationale

- Use newline-delimited JSON envelopes over TCP for the first version because it is human-readable, easy to debug, Unreal-friendly later, and does not require external dependencies.
- Keep the engine authoritative. The bridge only translates protocol messages into `submit(CommandPayload)` and translates `FrameDelta` or summary data back out to clients.
- Use latest-only frame delivery per client so the network path remains bounded when a consumer cannot keep up.
- Separate control messages from frame delivery semantics. Acknowledgements and protocol errors must not depend on whether a client is attached to frames.
- Start with a reference CLI client before Unreal. Messaging problems should be debuggable without an editor, assets, or a rendering stack in the loop.
- Keep transport code repo-owned and explicit. This project needs a protocol that is inspectable and evolvable, not a hidden dependency pile.

## Implementation Details

- `include/wf/net.hpp`, `src/net.cpp`: small cross-platform TCP socket helpers
- `include/wf/protocol.hpp`, `src/protocol.cpp`: versioned message envelope, command/frame mapping, and JSON-line codec
- `include/wf/bridge.hpp`, `src/bridge.cpp`: authoritative bridge runtime, session bookkeeping, and latest-only frame delivery
- `tools/wf_bridge_main.cpp`: bridge runtime executable
- `tools/wf_protocol_client_main.cpp`: reference CLI client / smoke client executable
- `scripts/protocol_smoke.ps1`: managed end-to-end protocol smoke path
- `tests/test_protocol.cpp`: protocol round-trip coverage plus in-process bridge smoke coverage
- `docs/messaging_protocol.md`: protocol semantics, envelope schema, and delivery guarantees
- `README.md`, `AGENTS.md`, `CODEX_HANDOVER.md`, `docs/toolchain_and_determinism.md`: workflow and status refresh

## Testing Strategy

- add focused tests for protocol mapping and the in-process bridge flow
- run `scripts\protocol_smoke.ps1 -Configuration Debug` against the repo-owned bridge and client executables
- keep `scripts\test.ps1`, `scripts\ingest_smoke.ps1`, `scripts\smoke_demo.ps1`, and `scripts\benchmark.ps1` green so the bridge layer does not regress the existing engine path
- record the bridge smoke output and note whether the synthetic benchmark digests stay unchanged, which they should for a transport-only phase

## Current Status

- Phase 2 is complete locally
- Phase 3 is complete locally
- the repo now has a versioned JSON-line protocol, authoritative bridge runtime, reference CLI client, and managed protocol smoke path

## Validation Evidence

Observed locally on March 15, 2026:

- `powershell -ExecutionPolicy Bypass -File scripts\configure.ps1`
- `powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug`
- `powershell -ExecutionPolicy Bypass -File scripts\benchmark.ps1 -Configuration Debug`

Key outputs:

- protocol smoke markers: `BRIDGE_READY`, `BRIDGE_SESSION_ACCEPTED`, `BRIDGE_COMMAND_ACCEPTED`, `PROTOCOL_CLIENT_SUCCESS`
- ingest smoke digest: `3761b7090ced4dcf`
- `small_smoke`: about `1365.34 ms`, digest `14688a2a8bdc2311`
- `interactive_medium`: about `12977.64 ms`, digest `184bc6ccc283ae3e`
- `acreage_stress`: about `31404.57 ms`, digest `ac7189d516a7e267`

Interpretation:

- the Phase 3 bridge is transport-only, and the synthetic benchmark digests stayed unchanged from the validated Phase 2 baseline
- runtime wall-clock stayed in the same band as the earlier validated baseline, which is the intended outcome for this slice

## Open Questions

- whether later protocol versions should expose tile payloads once the Unreal client needs them
- whether the repo should stay JSON-only or add an alternate binary frame channel after the Unreal client exists

## Implementation Checklist

- [x] Create the focused Phase 3 plan
- [x] Add the protocol envelope, codec, and JSON support
- [x] Add the authoritative bridge runtime
- [x] Add the reference CLI client and managed protocol smoke path
- [x] Add protocol and bridge tests
- [x] Update docs for the protocol and workflow
- [x] Run configure/build/test/protocol-smoke/demo-smoke/benchmark validation
- [x] Update handoff and toolchain notes for the Phase 3 baseline

## Documentation Updates

- add `docs/messaging_protocol.md`
- update `README.md` with the bridge workflow
- update `AGENTS.md` with the active Phase 3 plan and status
- update `CODEX_HANDOVER.md` summary sections for the protocol and bridge surfaces
- update `docs/toolchain_and_determinism.md` with the protocol smoke path and any benchmark confirmation
