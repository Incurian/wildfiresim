# Test Developer Notes

The test suite is meant to defend behavior, not just compilation.

## Structure

- `test_main.cpp`: lightweight harness entrypoint
- `test_harness.hpp`: local assertion helpers
- `support/`: reusable synthetic fixture builders
- focused `test_*.cpp` files grouped by runtime area

## Expectations

- Prefer deterministic checks, digests, or small synthetic fixtures over visual inspection.
- Add targeted regression coverage near the behavior you changed.
- Reuse the shared fixture builders when possible instead of copying setup into individual tests.
- If a digest changes intentionally, document why in the focused plan or handoff rather than silently rebaselining it.

## Typical Validation Strategy

- unit-style coverage through `wildfire_tests`
- workflow-level smoke through the managed scripts in [`../scripts/`](../scripts)
- benchmark reruns only when the change plausibly affects runtime cost
