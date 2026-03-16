## Overview

Normalize user-facing docs so they do not embed machine-specific absolute paths from the local validation environment.

The goal is to keep the documented workflows actionable while avoiding repo-root, Unreal-install, Python-environment, or WSL executable paths that only make sense on one machine.

## Scope

### Included

- replace machine-specific absolute paths in user-facing docs with generic placeholders or parameter-driven guidance
- keep the existing validated workflows intact
- update the current handoff for this docs-only slice

### Deferred

- internal agent docs and historical phase plans
- script default changes
- any runtime, build, or Unreal code changes

### Excluded

- rewriting the broader user documentation structure
- changing validation evidence beyond path normalization

## Design Decisions And Rationale

### Prefer placeholders over local absolute paths

Use forms like `<repo-root>`, `<python-env>`, `<your-unreal-root>`, and `WIN_PWSH` so the docs remain reusable across machines.

### Keep commands runnable with minimal translation

Where a command needs a machine-specific path, document the parameter or shell variable that the reader should substitute rather than dropping to vague prose.

### Limit the cleanup to user-facing surfaces

Historical slice plans and agent-only coordination docs may retain local evidence, but the docs a normal developer reads first should not assume one machine layout.

## Implementation Details

Touched user-facing docs:

- [`README.md`](../README.md)
- [`scripts/README.md`](../scripts/README.md)
- [`docs/first_time_setup.md`](first_time_setup.md)
- [`docs/toolchain_and_determinism.md`](toolchain_and_determinism.md)
- [`docs/unreal_client.md`](unreal_client.md)
- [`ue_client/README.md`](../ue_client/README.md)
- [`AGENTS.md`](../AGENTS.md)

## Testing Strategy

- scan the user-facing docs for absolute path patterns after the edits
- run `git diff --check`
- review the edited docs to make sure the placeholders still read clearly

## Current Status

The user-facing docs are now normalized away from local machine paths.

- WSL PowerShell examples use a generic `WIN_PWSH` pattern
- Unreal docs use `-EngineRoot <your-unreal-root>` guidance instead of a fixed drive path
- repo-local validation paths in toolchain notes use `<repo-root>`
- Python environment examples use `<python-env>`

## Implementation Checklist

- [x] identify user-facing docs with local absolute paths
- [x] replace hard-coded WSL PowerShell executable paths with generic guidance
- [x] replace hard-coded Unreal engine roots with generic parameter-driven guidance
- [x] replace repo-root and Python-environment examples with generic placeholders where needed
- [x] update `AGENTS.md` handoff for this slice
- [x] run doc-focused validation and commit the slice

## Validation Evidence

- user-facing doc scan no longer reports `D:\UE571`, `E:\wildfiresim`, `C:\Users\inc`, `D:\spaceswarm`, or `/mnt/c/Program Files/PowerShell/7/pwsh.exe`
- `git diff --check` remains the doc-hygiene gate for this slice

## Documentation Updates

- [`README.md`](../README.md)
- [`scripts/README.md`](../scripts/README.md)
- [`docs/first_time_setup.md`](first_time_setup.md)
- [`docs/toolchain_and_determinism.md`](toolchain_and_determinism.md)
- [`docs/unreal_client.md`](unreal_client.md)
- [`ue_client/README.md`](../ue_client/README.md)
- [`AGENTS.md`](../AGENTS.md)
