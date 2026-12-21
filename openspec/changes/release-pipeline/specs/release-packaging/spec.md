## ADDED Requirements

### Requirement: Conditional PR and Push CI
The monorepo CI SHALL build and test only affected plugins on Windows x64 pull requests and pushes to the default branch.

#### Scenario: Single-plugin change
- **WHEN** a commit or pull request modifies files only under `plugins/chopper/`
- **THEN** CI builds `Chopper` (Release `.clap` and `.vst3`) and runs `SamplerTests`
- **AND** CI does NOT build or test `Drummer`

#### Scenario: Shared root build change
- **WHEN** a commit or pull request modifies root `CMakeLists.txt` or `.github/**`
- **THEN** CI builds and tests all plugins in `plugins/` (`Chopper` + `SamplerTests`, `Drummer` + `DrummerTests`)

#### Scenario: Documentation or OpenSpec-only change
- **WHEN** a commit or pull request modifies only Markdown, `openspec/**`, or `docs/**` files
- **THEN** CI plugin builds are skipped

### Requirement: Tag-Driven Per-Plugin Releases
The release workflow SHALL publish a GitHub Release containing only the plugin targeted by a `<plugin>-v<semver>` tag on Windows x64.

#### Scenario: Releasing Chopper independently
- **WHEN** a maintainer pushes tag `chopper-v0.1.0`
- **THEN** the workflow configures and builds `Chopper` in Release mode for Windows x64 with embedded version `0.1.0`
- **AND** runs `SamplerTests` before packaging
- **AND** publishes a GitHub Release for `chopper-v0.1.0` without building or releasing `Drummer`

#### Scenario: Releasing Drummer independently
- **WHEN** a maintainer pushes tag `drummer-v0.1.0`
- **THEN** the workflow configures and builds `Drummer` in Release mode for Windows x64 with embedded version `0.1.0`
- **AND** runs `DrummerTests` before packaging
- **AND** publishes a GitHub Release for `drummer-v0.1.0` without building or releasing `Chopper`

#### Scenario: Test failure blocks release
- **WHEN** a plugin's CTest target fails during a release tag build
- **THEN** the workflow fails and SHALL NOT upload release assets or publish the GitHub Release

### Requirement: Portable Zip Packaging and Installability
Each published Windows x64 release SHALL attach a portable `.zip` archive and checksum file that allow a user to install the plugin manually without building from source.

#### Scenario: Release archive contents
- **WHEN** a release build for `<Plugin>` at `<version>` succeeds
- **THEN** GitHub Releases includes `<Plugin>-<version>-win-x64.zip` and `SHA256SUMS.txt`
- **AND** the `.zip` contains `<Plugin>.clap`, the `<Plugin>.vst3` bundle, and an `INSTALL.md` with target Windows plugin folders (`C:\Program Files\Common Files\CLAP\` and `C:\Program Files\Common Files\VST3\`) and DAW rescan steps

### Requirement: Reproducible Dependency Pinning
Release and CI builds SHALL use pinned dependency versions so a given tag rebuilds from identical upstream dependency commits.

#### Scenario: No floating branch tags in root CMake
- **WHEN** configuring the monorepo for CI or release
- **THEN** every `FetchContent_Declare` entry in root `CMakeLists.txt` (including `clap_juce_extensions`) specifies a fixed release tag or commit SHA rather than a floating branch name like `main`
