# Managed Script Developer Notes

These scripts are the repo-owned workflow contract. They should remain the first-class way to build, validate, and prepare data.

## Conventions

- Prefer one clear script per workflow instead of a large parameter maze.
- Keep outputs under `out/` in repo-local directories.
- Use [`Resolve-VisualStudioTools.ps1`](Resolve-VisualStudioTools.ps1) rather than assuming `cmake`, `ctest`, or MSBuild are on `PATH`.
- Mirror the user-facing workflow in [`../README.md`](../README.md) when adding or changing scripts.

## Design Intent

- C++ tools stay thin and scriptable.
- PowerShell scripts absorb local toolchain discovery and repetitive argument wiring.
- Python GIS stages stay optional behind [`install_gis_deps.ps1`](install_gis_deps.ps1).

## When Adding A New Script

- Prefer wrapping an existing repo tool instead of embedding core logic in PowerShell.
- Emit stable summary lines so validations are easy to document.
- Keep parameter names aligned with nearby scripts where the workflow shape is the same.
- Update root and module docs in the same slice.

## Typical Validation

- run the script directly through `pwsh.exe` from WSL or PowerShell on Windows
- confirm the output path and final summary lines are stable
- wire the script into the relevant focused plan and handoff notes if it becomes part of the validated workflow
