# Messaging Protocol

## Overview

Phase 3 adds the first repo-owned bidirectional protocol for the wildfire engine.

It is intentionally simple:

- transport: TCP
- framing: one JSON message per line
- protocol version: `wf_bridge_v1`
- authority: the bridge runtime is authoritative and maps client commands into the existing engine command path
- frame delivery: latest-only per attached client

The goal is debuggable integration, not a production service stack.

## Envelope

Every wire message is a single JSON object with these top-level fields:

- `protocol`: currently `wf_bridge_v1`
- `type`: message kind string
- `id`: sender-generated message identifier
- `correlation_id`: optional reference to an earlier message ID
- `payload`: kind-specific JSON object

Example:

```json
{"protocol":"wf_bridge_v1","type":"ping","id":"c3","payload":{"client_time_s":123.0}}
```

## Client To Server Messages

### `hello`

Starts the session.

Payload:

- `client_name`

The bridge requires `hello` before `attach`, `ping`, or `submit_command`.

### `attach`

Subscribes the client to frame updates.

Payload:

- `include_tile_payloads`

Current behavior:

- `include_tile_payloads=false` is supported
- `include_tile_payloads=true` is rejected in protocol v1

### `ping`

Health check / round-trip probe.

Payload:

- `client_time_s` optional

### `submit_command`

Submits an intervention command.

Payload:

- `command_type`: one of `ignite_point`, `ignite_line`, `dozer_line`, `retardant_drop`, `hose_line`
- shape fields appropriate to the command type
- `apply_time_s` optional; if omitted, the bridge schedules the command at the current authoritative sim time
- `label` optional; the bridge fills a protocol-default label if omitted

Geometry payloads:

- vectors use `{ "x": <number>, "y": <number> }`
- lines/tracks use `{ "points": [ ... ], "width_m": <number> }`

## Server To Client Messages

### `welcome`

Sent after a valid `hello`.

Payload:

- `session_id`
- `server_name`
- `frame_delivery`

### `attached`

Sent after a valid `attach`.

Payload:

- `sim_time_s`
- `frame_delivery`

### `pong`

Reply to `ping`.

Payload:

- `client_time_s` optional echo
- `server_time_s`

### `command_ack`

Reply to `submit_command`.

Payload:

- `accepted`
- `reason`
- `label`
- `apply_time_s`

Rejections are explicit and do not depend on frame attachment state.

### `protocol_error`

Sent for parse errors, invalid message direction, unsupported options, or handler failures.

Payload:

- `code`
- `message`

### `frame`

Published to attached clients.

Payload:

- `revision`
- `summary`
- `frame`

Current `summary` fields mirror `SnapshotSummary`.
Current `frame` fields include:

- `sim_time_s`
- `active_bounds_m`
- `front_samples`
- `applied_commands`
- `tiles`

Protocol v1 keeps tile payloads empty in the bridge path.

`applied_commands` is edge-triggered synchronization metadata. Once a frame export includes a given applied command, later exports do not replay that same command again unless a new command is applied.

## Delivery Semantics

### Control messages

`welcome`, `attached`, `pong`, `command_ack`, and `protocol_error` are queued reliably for the session.

### Frame messages

Frame delivery is latest-only per session.

Behavior:

- the bridge keeps the newest serialized frame
- if a client falls behind, any unsent older frame for that session is replaced by the newest one
- the simulation loop is therefore not stalled by a slow client accumulating unbounded frame backlog

This is the key backpressure rule for protocol v1.

## Runtime Surfaces

Primary runtime pieces:

- bridge runtime: `wildfire_bridge`
- reference client: `wildfire_protocol_client`
- managed smoke: `scripts/protocol_smoke.ps1`

The bridge uses the existing engine seams only:

- inbound commands map to `submit(CommandPayload)`
- outbound frame data maps to consumptive `buildFrameDelta(false)` plus `summary()`

## Smoke Workflow

```powershell
powershell -ExecutionPolicy Bypass -File scripts\configure.ps1
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug
```

A successful smoke run currently shows:

- `BRIDGE_READY`
- `BRIDGE_SESSION_ACCEPTED`
- `BRIDGE_COMMAND_ACCEPTED`
- `PROTOCOL_CLIENT_SUCCESS`

## Current Limits

- no authentication or encryption
- no durable replay log or persistence layer
- no compression or binary frame channel
- no tile-payload streaming in protocol v1
- no Unreal client in this phase

Those omissions are intentional. The current protocol is for authoritative bridge validation and client-debugging first.
