# Example Developer Notes

The example surface should stay intentionally small.

## Goals

- demonstrate public API usage without extra infrastructure
- provide a cheap smoke path for local validation
- avoid becoming a second client or a second benchmark harness

## Editing Guidance

- Prefer using only public headers from [`../include/`](../include).
- Keep setup readable enough to serve as onboarding code.
- If a new feature needs validation, add coverage in [`../tests/`](../tests) or a dedicated tool before expanding the demo substantially.

## Typical Validation

- `scripts\\smoke_demo.ps1 -Configuration Debug`
