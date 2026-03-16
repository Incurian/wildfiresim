# Engine Implementation Module

`src/` contains the runtime implementation behind the public headers in [`../include/`](../include).

Come here when you need to trace:

- spread behavior and timestep control
- weather and moisture updates
- manifest normalization and package loading
- protocol, bridge, and TCP runtime behavior
- benchmark and validation support code

Start here:

- [`engine.cpp`](engine.cpp): fire spread loop, commands, active tiles, frames
- [`weather.cpp`](weather.cpp): timeline interpolation and moisture updates
- [`ingest.cpp`](ingest.cpp): package and weather manifest loading
- [`scenario_prep.cpp`](scenario_prep.cpp): offline package emission support
- [`protocol.cpp`](protocol.cpp), [`bridge.cpp`](bridge.cpp), [`net.cpp`](net.cpp): messaging runtime
- [`validation.cpp`](validation.cpp): digests and report formatting

For internal organization, invariants, and editing guidance, see [`README.dev.md`](README.dev.md).
