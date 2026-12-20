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
cmake --build build --config Release
```

The first configure downloads JUCE, `clap-juce-extensions`, and `signalsmith-stretch` via `FetchContent`. After a successful configure, pin `clap_juce_extensions` `GIT_TAG` in `CMakeLists.txt` to the exact resolved commit SHA for reproducible builds.

## Build Outputs

Under `build/SamplingPlugin_artefacts/Release/`:

- **CLAP:** `CLAP/Sampler.clap`
- **VST3:** `VST3/Sampler.vst3`
- **Standalone:** `Standalone/Sampler.exe`

## Smoke-Test in FL Studio 2024+

1. Copy `Sampler.clap` into your CLAP plugin folder (commonly `C:\Program Files\Common Files\CLAP\`).
2. In FL Studio, open **Options -> Manage plugins** and run **Find installed plugins**.
3. Load **Sampler** onto a channel and confirm the `1280 × 720` dark-studio shell opens and outputs clean silence.
