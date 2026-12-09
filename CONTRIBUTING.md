# Contributing to RetroModern

## Before you start

1. Read [ENGINE_ARCHITECTURE.md](ENGINE_ARCHITECTURE.md) for module boundaries and conventions.
2. Check [ROADMAP.md](ROADMAP.md) for the current milestone. Work on that milestone unless agreed otherwise.
3. Coding, rendering, editor and other conventions are defined in `.cursor/rules/`. They apply to human and AI contributors alike.

## Making a change

- Keep changes small and focused on one milestone item.
- Search for an existing system before adding a new one; extend it instead of duplicating it.
- Start every new code file with the authorship header block (author, creation date, file path, description). The exact format for each language is in `.cursor/rules/file-headers.mdc`.
- Format changed C++ files with `clang-format` (configuration in `.clang-format`).
- Build and run the tests before submitting. Report anything you could not verify.
- Add or update tests: round-trip tests for serialized data, regression tests for bug fixes.
- Update `CHANGELOG.md` under `[Unreleased]` for user-visible changes, tick verified items in `ROADMAP.md`, and update documentation for the behaviour you changed.

## Changes that need approval first

- Adding, removing or upgrading a third-party dependency.
- Changing a public engine interface or a serialization format.
- Moving module boundaries or otherwise changing the architecture.

Describe the current design, the limitation, the proposed alternative, its trade-offs and the migration impact. Approved decisions are recorded in the decision log in `ENGINE_ARCHITECTURE.md`.
