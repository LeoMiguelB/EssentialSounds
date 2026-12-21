# EssentialSounds

A C++20 / JUCE 8 monorepo for focused, CLAP-first audio plugins (`CLAP`, `VST3`, `Standalone`). All plugins share pinned dependencies (`JUCE 8`, `clap-juce-extensions`, `Signalsmith Stretch`) managed from the root [CMakeLists.txt](CMakeLists.txt).

## Plugins

| Plugin | Description | Formats | Docs |
| :--- | :--- | :--- | :--- |
| <img src="plugins/chopper/assets/chopper-icon.png" width="24" height="24" align="absmiddle" /> **[Chopper](plugins/chopper/)** | Keyboard-first sampling instrument with live/BPM chopping, global pitch/stretch (`Spectral` & `Varispeed`), `Declick`, DAW tempo `Sync`, and a Wave Candy-style Spectrum Inspector | `CLAP` · `VST3` · `Standalone` | [README](plugins/chopper/README.md) · [User Manual](plugins/chopper/docs/USER-MANUAL.md) |
| **[Drummer](plugins/drummer/)** | Focused 16-slot (4×4) drum kit instrument with drag-and-drop & OS picker loading, pad renaming & reordering, `Mute`/`Solo`, `Learn Key`, `Vel: ON/OFF`, and `Choke Group` (`None \| A \| B`) | `CLAP` · `VST3` · `Standalone` | [README](plugins/drummer/README.md) · [OpenSpec](plugins/drummer/openspec/) |

## Repository Layout

```text
EssentialSounds/
├── CMakeLists.txt      # Shared dependencies & plugin subdirectories
├── BUILD.md            # Windows toolchain setup
└── plugins/
    ├── chopper/        # Chopper sampling plugin
    └── drummer/        # Drummer 16-slot drum kit plugin
```

## Building & Testing (Windows)

Prerequisites: **CMake** and **Visual Studio 2022 Build Tools** (`VCTools` workload). See [BUILD.md](BUILD.md).

```powershell
# Configure once from the monorepo root
cmake -S . -B build

# Build CLAP plugins & integration tests
cmake --build build --config Release --target SamplingPlugin_CLAP Drummer_CLAP SamplerTests DrummerTests

# Run all tests
ctest --test-dir build -C Release --output-on-failure

# Build Debug Standalone executables
cmake --build build --config Debug --target SamplingPlugin_Standalone Drummer_Standalone
```

Outputs:
- `build\plugins\chopper\SamplingPlugin_artefacts\Release\CLAP\Chopper.clap`
- `build\plugins\drummer\Drummer_artefacts\Release\CLAP\Drummer.clap`
- `build\plugins\chopper\SamplingPlugin_artefacts\Debug\Standalone\Chopper.exe`
- `build\plugins\drummer\Drummer_artefacts\Debug\Standalone\Drummer.exe`
