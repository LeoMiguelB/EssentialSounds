## 1. Reproducibility & Version Plumbing
- [x] 1.1 Pin `clap_juce_extensions` `GIT_TAG` in root `CMakeLists.txt` to a fixed commit SHA and verify local configure succeeds.
- [x] 1.2 Add per-plugin `VERSION` support in `plugins/chopper/CMakeLists.txt` and `plugins/drummer/CMakeLists.txt` (forwarded to `juce_add_plugin(... VERSION ...)` with sensible defaults or CMake option overrides).
- [x] 1.3 Update `BUILD.md` if needed so local build/version instructions stay aligned with pinned deps.

## 2. Install Documentation Template
- [x] 2.1 Add a concise `INSTALL.md` (or per-plugin install doc template) covering Windows `CLAP` and `VST3` installation paths, FL Studio plugin rescan steps, and a brief note on unsigned binaries.

## 3. GitHub Workflows (Windows x64)
- [x] 3.1 Add `.github/workflows/ci.yml` with `paths-ignore` for docs/OpenSpec-only changes, path-filtered jobs for `plugins/chopper/**` and `plugins/drummer/**`, and full-matrix trigger on root `CMakeLists.txt` and `.github/**`.
- [x] 3.2 Add FetchContent / CMake caching to CI and release workflows to minimize repeated JUCE downloads/rebuilds.
- [x] 3.3 Add `.github/workflows/release.yml` triggered by `chopper-v*` and `drummer-v*` tags that:
  - builds only the tagged plugin (Release `.clap` + `.vst3`, Windows x64) with matching `VERSION`
  - runs the plugin's CTest target (`SamplerTests` or `DrummerTests`) and blocks publish on failure
  - packages `<Plugin>-<version>-win-x64.zip` (`.clap`, `.vst3`, `INSTALL.md`) and `SHA256SUMS.txt`
  - publishes a GitHub Release with those assets.

## 4. Verification
- [ ] 4.1 Verify CI skips a docs-only change, runs only the touched plugin for a single-plugin change, and runs both for a root `CMakeLists.txt` change.
  - Note: root `CMakeLists.txt` + `.github/**` push (`71d2178`) triggered both `drummer` (passed) and `chopper` (in progress).
- [ ] 4.2 Test a pre-release tag (e.g., `chopper-v0.1.0-rc1` or `drummer-v0.1.0-rc1`), download the `.zip`, verify `SHA256SUMS.txt`, and confirm `.clap` / `.vst3` load cleanly in FL Studio.
  - Verified on `chopper-v0.1.0-rc1`: workflow succeeded, `.zip` downloaded, `SHA256SUMS.txt` matched, contents confirmed (`Chopper.clap`, `Chopper.vst3`, `INSTALL.md`). Remaining: manual FL Studio load check.
- [ ] 4.3 Validate and archive the `release-pipeline` OpenSpec change once verified.
