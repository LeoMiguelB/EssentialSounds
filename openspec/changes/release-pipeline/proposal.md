# Change: GitHub Release Pipeline & Conditional CI (`release-pipeline`)

## Why
Currently, plugins in **EssentialSounds** (`Chopper` and `Drummer`) are built locally with manual Windows commands and copied or symlinked into DAW plugin folders. There is no GitHub CI to verify changes or automated way to produce installable releases.

Adding a minimal root-level release contract gives every plugin in `plugins/` a predictable, reproducible Windows x64 build, test, packaging, and GitHub Release workflow—without rebuilding unrelated plugins on every commit or release.

## What Changes
- Establish a minimal root `openspec/` for cross-cutting monorepo capabilities (starting with `release-packaging`).
- Add **path-filtered PR/push CI** on Windows x64:
  - Skip CI on documentation/OpenSpec-only changes (`*.md`, `**/openspec/**`, `**/docs/**`).
  - Build and test only the changed plugin (`plugins/chopper/**` -> `Chopper` + `SamplerTests`; `plugins/drummer/**` -> `Drummer` + `DrummerTests`).
  - Build and test **all** plugins when shared root build inputs change (`CMakeLists.txt`, `.github/**`).
- Add **tag-driven per-plugin GitHub Releases** on Windows x64:
  - `chopper-v<semver>` builds, tests, packages, and publishes only **Chopper**.
  - `drummer-v<semver>` builds, tests, packages, and publishes only **Drummer**.
  - Pass per-plugin `VERSION` into `juce_add_plugin(...)` so the compiled binary metadata matches the release tag.
  - Package each release as a portable `.zip` containing the plugin's `.clap`, `.vst3`, and an `INSTALL.md`, uploaded alongside `SHA256SUMS.txt`.
- Pin `clap_juce_extensions` `GIT_TAG` in root `CMakeLists.txt` to a fixed commit SHA (replacing `main`) for reproducible CI and release builds.

## Non-Goals
- macOS, Linux, and AU builds (Windows x64 only for v1).
- Packaging the `Standalone` `.exe` in v1 release zips.
- Native installers (Inno Setup / WiX) or automated PowerShell install scripts.
- Code signing / SmartScreen reputation certificates.
- Automated version bumping or release-note generation from commit history.
- Extracting a shared C++ `common/` library across plugins.
