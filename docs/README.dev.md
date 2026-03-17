# Documentation Developer Notes

`docs/` is split by purpose so stable references, process notes, active plans, and archived history do not all compete in one flat directory.

## Active Layout

- `guides/`: onboarding and first-time setup
- `reference/`: stable technical reference material
- `roadmap/`: repo-level sequencing and milestone intent
- `process/`: contribution, planning, and documentation workflow
- `plans/`: active in-progress focused slice plans
- `.archive/`: completed, rejected, or superseded dated docs

## Stable References

Keep these current when behavior or workflow changes:

- front-page overflow snapshot: [`reference/project_snapshot.md`](reference/project_snapshot.md)
- roadmap: [`roadmap/wildfire_sim_development_plan.md`](roadmap/wildfire_sim_development_plan.md)
- toolchain and validation notes: [`reference/toolchain_and_determinism.md`](reference/toolchain_and_determinism.md)
- ingest contracts: [`reference/landscape_weather_ingest.md`](reference/landscape_weather_ingest.md)
- protocol notes: [`reference/messaging_protocol.md`](reference/messaging_protocol.md)
- Unreal workflow: [`reference/unreal_client.md`](reference/unreal_client.md)
- architecture handoff: [`reference/CODEX_HANDOVER.md`](reference/CODEX_HANDOVER.md)
- model notes: [`reference/MODEL_NOTES.md`](reference/MODEL_NOTES.md)

## Focused Plans

- Create active focused plans under `docs/plans/` using the `YYYY-MM-DD_<slice>_plan.md` naming pattern.
- Keep the plan updated while the slice is in progress.
- Add new focused plans to [`../AGENTS.md`](../AGENTS.md) current workstream and handoff in the same slice.
- When a focused plan is completed, rejected, or superseded, move it to `docs/.archive/`.
- `docs/.archive/` is gitignored for new scratch/history files, so normal archival should happen by moving an already tracked plan there.

## Repo-Wide Doc Responsibilities

- [`../README.md`](../README.md): user-facing front page and primary repo entrypoint
- [`../AGENTS.md`](../AGENTS.md): canonical agent contract and current handoff
- [`reference/CODEX_HANDOVER.md`](reference/CODEX_HANDOVER.md): one-file architecture snapshot
- [`reference/MODEL_NOTES.md`](reference/MODEL_NOTES.md): modeling assumptions and deferred upgrades
