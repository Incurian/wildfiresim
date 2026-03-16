# Public API Module

`include/` is the consumer-facing C++ surface for `wildfiresim`.

Come here when you need to:

- embed the engine in another executable
- load landscape or weather data through the supported runtime seams
- submit commands or pull frame state
- integrate with the protocol or bridge layer from C++

Start here:

- [`wf/engine.hpp`](wf/engine.hpp): authoritative simulation API
- [`wf/commands.hpp`](wf/commands.hpp): ignitions and suppression inputs
- [`wf/ingest.hpp`](wf/ingest.hpp): runtime manifest loading
- [`wf/scenario_prep.hpp`](wf/scenario_prep.hpp): offline package-prep API
- [`wf/protocol.hpp`](wf/protocol.hpp), [`wf/bridge.hpp`](wf/bridge.hpp): transport-facing integration
- [`wf/validation.hpp`](wf/validation.hpp): digests and benchmark helpers

Important assumptions:

- the engine is the sole authority for fire state
- units are SI unless a name says otherwise
- runtime ingest expects already-normalized package inputs

For header organization, maintenance rules, and validation expectations, see [`README.dev.md`](README.dev.md).
