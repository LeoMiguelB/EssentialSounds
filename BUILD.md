# Building on Windows

## Prerequisites

Install CMake, Ninja, and the Visual Studio 2022 C++ Build Tools via `winget`:

```powershell
winget install -e --id Kitware.CMake
winget install -e --id Ninja-build.Ninja
winget install -e --id Microsoft.VisualStudio.2022.BuildTools --override "--quiet --wait --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
```

Open a new terminal after installation so `cmake` and `ninja` are on `PATH`.

## Configure & Build

```powershell
cmake -B build
cmake --build build --config Release --parallel
```

The first configure downloads pinned versions of JUCE (`8.0.18-security`), `clap-juce-extensions` (`cacbc07d54a86f35c2c4430ab37cdb57b6b746da`), and `signalsmith-stretch` (`1.4.0`) via `FetchContent`.

To override an individual plugin version at configure time:

```powershell
cmake -B build "-DCHOPPER_VERSION=0.1.0" "-DDRUMMER_VERSION=0.1.0"
```

## Run Tests

```powershell
ctest --test-dir build --output-on-failure -C Release
```

## Build Outputs

Under `build/plugins/`:

- **Chopper** (`chopper/SamplingPlugin_artefacts/Release/`):
  - `CLAP/Chopper.clap`
  - `VST3/Chopper.vst3`
  - `Standalone/Chopper.exe`
- **Drummer** (`drummer/Drummer_artefacts/Release/`):
  - `CLAP/Drummer.clap`
  - `VST3/Drummer.vst3`
  - `Standalone/Drummer.exe`

## Releases

GitHub Releases are triggered per plugin by pushing a version tag:

- `chopper-v<semver>` (e.g., `chopper-v0.1.0` or `chopper-v0.1.0-rc1`)
- `drummer-v<semver>` (e.g., `drummer-v0.1.0` or `drummer-v0.1.0-rc1`)

Each release builds Release `.clap` and `.vst3` for Windows x64, runs that plugin's CTest suite, and attaches `<Plugin>-<version>-win-x64.zip` and `SHA256SUMS.txt`.
