# Data Developer Notes

Checked-in data should stay small, purposeful, and reproducible.

## Expectations

- `fuel/` is provenance-bearing source data, not scratch output.
- `fixtures/` should stay minimal while still exercising the behavior they are meant to validate.
- If a fixture comes from a larger real-world input, record the transform or subset logic in repo docs.

## When Updating Data

- Keep deterministic fixture names and stable directory structure where practical.
- Update any affected digests, plans, and workflow docs in the same slice.
- Do not let generated scratch output drift into `data/`; use `out/` for transient results.

## Related Docs

- [`../docs/reference/fuel_catalog_provenance.md`](../docs/reference/fuel_catalog_provenance.md)
- [`../docs/reference/landscape_weather_ingest.md`](../docs/reference/landscape_weather_ingest.md)
- [`../docs/reference/toolchain_and_determinism.md`](../docs/reference/toolchain_and_determinism.md)
