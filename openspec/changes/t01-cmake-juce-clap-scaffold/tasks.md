# Tasks

## 1. Repository & Build Scaffolding
- [x] 1.1 Create `.gitignore` covering `build/`, `out/`, `.vs/`, `CMakeUserPresets.json`, and OS artifacts.
- [x] 1.2 Create `CMakeLists.txt` (C++20) with pinned `FetchContent` declarations for **JUCE 8**, **`clap-juce-extensions`**, and **Signalsmith Stretch** (INTERFACE header-only target).
- [x] 1.3 Define the plugin target (`IS_SYNTH TRUE`, `NEEDS_MIDI_INPUT TRUE`, `CLAP`, `VST3`, `Standalone`, plus `AU` on macOS) and link `signalsmith-stretch` and required JUCE modules (`juce_audio_utils`, `juce_audio_formats`, `juce_dsp`).

## 2. Minimal Plugin Shell
- [x] 2.1 Implement `src/PluginProcessor.h` and `src/PluginProcessor.cpp` with stereo output bus, MIDI input enabled, and a zero-allocation `processBlock` that clears output buffers cleanly.
- [x] 2.2 Implement `src/PluginEditor.h` and `src/PluginEditor.cpp` rendering a `1280 × 720` resizable dark-studio shell (`#16181D`) with subtle placeholder title text.
- [x] 2.3 Add `BUILD.md` documenting Windows prerequisites (`CMake`, Visual Studio Build Tools w/ C++ workload) and exact configure/build commands for `Standalone`, `CLAP`, and `VST3`.

## 3. Verification
- [ ] 3.1 Confirm Windows build toolchain is installed (`cmake`, MSVC/Ninja).
- [ ] 3.2 Run `cmake -B build` and `cmake --build build --config Release` and verify `CLAP`, `VST3`, and `Standalone` artifacts are generated cleanly.
- [ ] 3.3 Launch the `Standalone` app and verify the `1280 × 720` dark-studio window opens with no errors or audio glitches.
- [ ] 3.4 Scan and load the `.clap` binary in a CLAP host (e.g., FL Studio 2024+) and confirm it opens and outputs clean silence.
