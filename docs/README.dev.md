# Documentation Developer Notes

This module mixes stable reference docs with focused implementation plans.

## Stable References

Keep these current when behavior or workflow changes:

- roadmap: [`wildfire_sim_development_plan.md`](wildfire_sim_development_plan.md)
- toolchain and validation notes: [`toolchain_and_determinism.md`](toolchain_and_determinism.md)
- ingest contracts: [`landscape_weather_ingest.md`](landscape_weather_ingest.md)
- protocol notes: [`messaging_protocol.md`](messaging_protocol.md)
- Unreal workflow: [`unreal_client.md`](unreal_client.md)

## Focused Plans

- Use the `YYYY-MM-DD_<slice>_plan.md` naming pattern.
- Keep the plan updated while the slice is in progress.
- Add new focused plans to [`../AGENTS.md`](../AGENTS.md) current workstream and handoff in the same slice.

## Repo-Wide Doc Responsibilities

- [`../README.md`](../README.md): developer-facing overview and workflow
- [`../AGENTS.md`](../AGENTS.md): canonical agent contract and current handoff
- [`../CODEX_HANDOVER.md`](../CODEX_HANDOVER.md): one-file architecture snapshot
- [`../MODEL_NOTES.md`](../MODEL_NOTES.md): modeling assumptions and deferred upgrades
