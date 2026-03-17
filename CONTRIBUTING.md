# Contributing

Thanks for contributing to `wildfiresim`.

## Start Here

- first-time setup and bring-up: [docs/guides/first_time_setup.md](/mnt/e/wildfiresim/docs/guides/first_time_setup.md)
- repo front page and navigation: [README.md](/mnt/e/wildfiresim/README.md)
- managed script entrypoints: [scripts/README.md](/mnt/e/wildfiresim/scripts/README.md)
- planning process: [docs/process/planning_sop.md](/mnt/e/wildfiresim/docs/process/planning_sop.md)

## Development Workflow

- use the managed scripts in `scripts/` for configure, build, test, smoke, benchmark, and data-prep flows
- prefer the Windows-first PowerShell workflows even when editing from WSL
- keep changes focused and avoid mixing unrelated cleanup with behavior changes
- update docs when behavior, workflow, or public repo navigation changes

## Validation Expectations

Before landing a non-trivial change, use the repo's managed validation surface as appropriate:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\test.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\ingest_smoke.ps1 -Configuration Debug
powershell -ExecutionPolicy Bypass -File scripts\protocol_smoke.ps1 -Configuration Debug
```

For modeling, ingest, or performance work, use stronger validation than a visual demo when possible. The detailed validation and toolchain notes live in [docs/reference/toolchain_and_determinism.md](/mnt/e/wildfiresim/docs/reference/toolchain_and_determinism.md).

## Planning And Docs

- create active focused plans under `docs/plans/`
- move completed, rejected, or superseded plans to `docs/.archive/`
- keep stable technical references under `docs/reference/`
- keep onboarding material under `docs/guides/`

## Release Boundary

Repository-authored code, scripts, and docs are MIT-licensed under [LICENSE](/mnt/e/wildfiresim/LICENSE).

Important boundary:

- the optional Unreal client source is part of the repo
- Unreal Engine itself is separate software from Epic and is not relicensed by this repo
- if distributing an MIT-only bundle, keep Unreal Engine and any Unreal-built packaged client outside that bundle
