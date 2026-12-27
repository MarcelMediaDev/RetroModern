# Working in RetroModern

Read [CONTRIBUTING](CONTRIBUTING.md), [architecture and decisions](ENGINE_ARCHITECTURE.md), [roadmap](ROADMAP.md), the latest changelog and the relevant Documentation/Developer pages. Apply .cursor/rules/project-overview.mdc and cursor-workflow.mdc plus the rules matching the files you touch. Preserve those rules. Inspect callers and tests before changing behaviour. Distinguish proposals in those documents from actual CMake targets and source.

## Current work

The creator paused general engine work after Phase 8. For TNRF follow [the game plan](Documentation/Developer/TNRF/Plan.md) and [project instructions](Projects/TNRF/AGENTS.md), including when working on its documentation. The approved opening sequence begins with the title and living file select. Do one scoped, verifiable step at a time. Do not resume Phases 9 or 10 as a backlog.

## Boundaries

- Keep project content under Projects and general facilities in their owning Engine modules. Engine depends on neither host. Runtime never links Editor. Keep EnTT out of Renderer, GPU calls in its backend and Geometry CPU-only. Use registered types, importers and commands. Check Tools/check_includes.py.
- Use C++23, MSVC, .clang-format, repository-relative includes and the exact .cursor/rules/file-headers.mdc block for new code. Prefer RAII, rm::Result for recoverable errors, exhaustive enum switches and existing logging. Use explicit source lists and target defaults. Keep dependencies private to their owners.
- Use metres, right-handed Y-up, forward -Z, quaternions and seconds. Preserve GUIDs, sidecars and author edits. Use metadata-driven serialization and atomic writes. Never persist transient handles. Keep editor modifications undoable.
- Obtain approval for dependency, public API, format or architecture changes. Explain the limitation, alternatives, trade-offs and migration first. Log approved structural decisions in ENGINE_ARCHITECTURE.md. No speculative systems.
- Measure substantial work with RM_PROFILE_SCOPE and frame stats. Avoid allocations, blocking and file access in hot paths. Check repeated loads and resource growth.

## Verification

Use the VS x64 developer prompt and the README presets. Run `cmake --preset windows-debug`, `cmake --build --preset windows-debug` and `ctest --preset windows-debug`. Follow testing-and-quality.mdc for deterministic Catch2 coverage, fixtures, regression tests, GPU tags and Sandbox samples. Check changed interactions by hand in applicable hosts.

Update subsystem docs, Lua API examples for bindings, changelog for user-facing changes and only verified roadmap items. Report actual commands, failures, skips, manual evidence and remaining debt. Preserve unrelated working tree changes.

## Live development

Check for a running Editor or Runtime before launching another. See Documentation/Developer/LiveDevelopment.md for current support. Run `python Tools/live.py discover` and check `get_status` and `get_capabilities` for the target PID. Use the Developer Bridge for supported operations. See Documentation/Developer/DeveloperBridge.md for MCP setup and the CLI fallback. Check operation IDs and failed counts in `get_reload_history` and read `get_errors`. Prefer supported live reloads, confirm completion and inspect runtime errors. Test behavior in the running host and capture screenshots for visual changes. A shader check count alone does not prove success. Avoid unnecessary rebuilds and restarts. Report when native changes require them.
