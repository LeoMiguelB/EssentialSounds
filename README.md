# EssentialSounds

A C++20 / JUCE 8 monorepo for focused, CLAP-first audio plugins (`CLAP`, `VST3`, `Standalone`). All plugins share pinned dependencies (`JUCE 8`, `clap-juce-extensions`, `Signalsmith Stretch`) managed from the root [CMakeLists.txt](CMakeLists.txt).

## Plugins

| Plugin | Description | Formats | Docs |
| :--- | :--- | :--- | :--- |
| <img src="plugins/chopper/assets/chopper-icon.png" width="24" height="24" align="absmiddle" /> **[Chopper](plugins/chopper/)** | Keyboard-first sampling & 16-slot drum instrument with live/BPM chopping, global pitch/stretch (`Spectral` & `Varispeed`), `Declick`, DAW tempo `Sync`, and a Wave Candy-style Spectrum Inspector | `CLAP` · `VST3` · `Standalone` | [README](plugins/chopper/README.md) · [User Manual](plugins/chopper/docs/USER-MANUAL.md) |

## Repository Layout

```text
EssentialSounds/
├── CMakeLists.txt      # Shared dependencies & plugin subdirectories
├── BUILD.md            # Windows toolchain setup
└── plugins/
    └── chopper/        # Chopper sampler & drum grid plugin
        ├── assets/
        ├── docs/
        ├── openspec/
        ├── src/
        └── tests/
```

## Building & Testing (Windows)

Prerequisites: **CMake** and **Visual Studio 2022 Build Tools** (`VCTools` workload). See [BUILD.md](BUILD.md).

```powershell
# Configure once from the monorepo root
cmake -S . -B build

# Build Chopper CLAP plugin & integration tests
cmake --build build --config Release --target SamplingPlugin_CLAP SamplerTests

# Run tests
ctest --test-dir build -C Release --output-on-failure

# Build Debug Standalone executable
cmake --build build --config Debug --target SamplingPlugin_Standalone
```

Outputs:
- `build\plugins\chopper\SamplingPlugin_artefacts\Release\CLAP\Chopper.clap`
- `build\plugins\chopper\SamplingPlugin_artefacts\Debug\Standalone\Chopper.exe`
