# Building EssentialSounds Plugins

## Windows Prerequisites

Install CMake, Ninja, and the Visual Studio 2022 C++ Build Tools via `winget`:

```powershell
winget install -e --id Kitware.CMake
winget install -e --id Ninja-build.Ninja
winget install -e --id Microsoft.VisualStudio.2022.BuildTools --override "--quiet --wait --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
```

Open a new terminal after installation so `cmake` and `ninja` are on `PATH`.

## Linux Prerequisites (Ubuntu / Debian)

```bash
sudo apt-get update
sudo apt-get install -y --no-install-recommends \
  build-essential gcc-12 g++-12 cmake ninja-build pkg-config \
  libasound2-dev libjack-jackd2-dev \
  libfreetype-dev libfontconfig1-dev \
  libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev libxcomposite-dev \
  libgtk-3-dev xvfb
```

## Configure & Build

**Windows:**

```powershell
cmake -B build -A x64
cmake --build build --config Release --parallel
```

**Linux:**

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc-12 -DCMAKE_CXX_COMPILER=g++-12
cmake --build build --parallel
```

The first configure downloads pinned versions of JUCE (`8.0.18-security`), `clap-juce-extensions` (`cacbc07d54a86f35c2c4430ab37cdb57b6b746da`), and `signalsmith-stretch` (`1.4.0`) via `FetchContent`.

To override an individual plugin version at configure time:

```bash
cmake -B build "-DCHOPPER_VERSION=0.1.0" "-DDRUMMER_VERSION=0.1.0" "-DE1073_VERSION=0.1.0"
```

## Run Tests

**Windows:**

```powershell
ctest --test-dir build --output-on-failure -C Release
```

**Linux:**

`SamplerTests` and `DrummerTests` instantiate the plugin editor and need `xvfb-run` in headless environments; `E1073Tests` is purely headless.

```bash
xvfb-run -a ctest --test-dir build --output-on-failure
```

## Build Outputs

Under `build/plugins/`:

- **Chopper** (`chopper/SamplingPlugin_artefacts/Release/`):
  - `CLAP/Chopper.clap`
  - `VST3/Chopper.vst3`
  - `Standalone/Chopper` (`.exe` on Windows)
- **Drummer** (`drummer/Drummer_artefacts/Release/`):
  - `CLAP/Drummer.clap`
  - `VST3/Drummer.vst3`
  - `Standalone/Drummer` (`.exe` on Windows)
- **E1073** (`e1073/E1073_artefacts/Release/`):
  - `CLAP/E1073.clap`
  - `VST3/E1073.vst3`
  - `Standalone/E1073` (`.exe` on Windows)

## Releases

GitHub Releases are triggered per plugin by pushing a version tag:

- `chopper-v<semver>` (e.g., `chopper-v0.1.0` or `chopper-v0.1.0-rc1`)
- `drummer-v<semver>` (e.g., `drummer-v0.1.0` or `drummer-v0.1.0-rc1`)
- `e1073-v<semver>` (e.g., `e1073-v0.1.0` or `e1073-v0.1.0-rc1`)

Each release builds Release `.clap` and `.vst3` for **Windows x64** (`windows-latest`) and **Linux x64** (`ubuntu-22.04` for broad glibc compatibility), runs that plugin's CTest suite, and attaches:

- `<Plugin>-<version>-win-x64.zip`
- `<Plugin>-<version>-linux-x64.tar.gz`
- `SHA256SUMS.txt`
