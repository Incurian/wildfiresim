# Test Module

`tests/` contains the repo-owned regression and smoke coverage for the core engine, ingest path, protocol layer, and validation helpers.

Run the suite with:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
```

Coverage currently includes:

- geometry helpers
- fuel catalog consistency
- ingest and scenario preparation
- weather and moisture behavior
- engine smoke, terrain, overlays, active tiles, and spotting
- protocol mapping
- digest and validation helpers

Shared fixture builders live under [`support/`](support).

For test design rules and how to extend the suite, see [`README.dev.md`](README.dev.md).
