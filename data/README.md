# Data Module

`data/` contains the checked-in source tables and small fixtures that make the repo reproducible.

Primary contents:

- [`fuel/`](fuel): canonical Scott/Burgan source table used for provenance and runtime consistency checks
- [`fixtures/`](fixtures): landscape, weather, LANDFIRE, LFPS, and protocol-adjacent sample inputs used by the managed smoke paths

Use this module when you need:

- a known-good sample input for ingest or preprocessing
- the canonical fuel provenance table
- a deterministic local fixture for a new regression or tool

For fixture update rules and provenance expectations, see [`README.dev.md`](README.dev.md).
