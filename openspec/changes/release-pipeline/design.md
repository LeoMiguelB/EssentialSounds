# Design: Release Pipeline & Conditional CI

## Context
- Monorepo layout: `plugins/chopper/` (`SamplingPlugin` -> product `Chopper`, test `SamplerTests`) and `plugins/drummer/` (`Drummer`, test `DrummerTests`).
- Shared dependencies in root `CMakeLists.txt`: `JUCE` (`8.0.18-security`), `clap_juce_extensions` (currently `main` — must be pinned), and `signalsmith_stretch` (`1.4.0`).
- Neither plugin currently passes `VERSION` to `juce_add_plugin(...)`; only root `project(EssentialSounds VERSION 0.1.0)` is set.
- Both plugins are currently self-contained with no shared C++ source directory.

## Goals / Non-Goals
- **Goals:** Fast feedback on PR/push, zero-guesswork tag-driven releases, easy drag-and-drop Windows installation for FL Studio / DAW users, reproducible dependency versions.
- **Non-Goals:** Cross-platform matrix, installers, code signing, auto-versioning, diff-based release detection.

## Decisions

### 1. Tag-driven per-plugin releases instead of single suite tags
- Tags follow `<plugin>-v<semver>` (e.g., `chopper-v0.1.0`, `drummer-v0.1.0`).
- The tag prefix deterministically selects which plugin to build, test, zip, and publish. No git-diff logic is needed during release builds.
- The tag version (`<semver>`) is validated against or passed into CMake (`-DPLUGIN_VERSION=<semver>`) and forwarded to `juce_add_plugin(... VERSION ...)`.

### 2. Path-filtered PR/push CI
- Use a single CI workflow with path detection (e.g., `dorny/paths-filter`) or per-plugin jobs:
  - `chopper`: `plugins/chopper/**`
  - `drummer`: `plugins/drummer/**`
  - `all`: root `CMakeLists.txt`, `.github/**` (and any future `libs/**` or `common/**`)
- Docs/OpenSpec-only commits (`**.md`, `**/openspec/**`, `**/docs/**`) are excluded via `paths-ignore` so they consume no runner minutes.

### 3. Portable `.zip` layout & install instructions
Each GitHub Release attaches:
- `<Plugin>-<version>-win-x64.zip` containing:
  - `<Plugin>.clap`
  - `<Plugin>.vst3/` (bundle directory)
  - `INSTALL.md` (default Windows `CLAP` and `VST3` folders + FL Studio rescan steps)
- `SHA256SUMS.txt` covering the release `.zip`.

### 4. Reproducibility & caching
- Pin `clap_juce_extensions` to a resolved commit SHA in root `CMakeLists.txt`.
- Cache CMake/FetchContent build outputs (or `build/_deps` + compiler cache) keyed on OS and root `CMakeLists.txt` hash so single-plugin CI runs don't repeatedly re-download and rebuild JUCE from scratch.

## Risks / Trade-offs
- **Future shared code:** When a shared `common/` or `libs/` folder is added later, it must be added to the `all` trigger list in CI so cross-plugin regressions are caught.
- **Unsigned binaries:** Windows SmartScreen / some hosts may show standard warnings for unsigned plugins; documented as a known v1 trade-off in `INSTALL.md` and non-goals.
- **CMake `VERSION` plumbing:** Passing an explicit version per plugin avoids accidentally bumping one plugin's binary version when releasing the other.
