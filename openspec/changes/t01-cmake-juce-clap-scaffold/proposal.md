# Proposal

## Why
Before any parallel audio, DSP, analysis, or UI tickets (`T-02`–`T-15`) can begin, the repository needs a reproducible C++20 CMake build system and minimal plugin shell targeting **CLAP** (with **Standalone** and **VST3** built from the same target). Pinning our dependencies up front prevents silent breakage between **JUCE 8** and **`clap-juce-extensions`** and gives developers a fast Standalone window to verify UI and DSP work without launching a DAW on every compile.

## What Changes
- Add a root `CMakeLists.txt` (C++20) defining the plugin project and enabling `CLAP`, `VST3`, and `Standalone` targets (with `AU` enabled automatically on macOS).
- Pin exact versions/commits of **JUCE 8**, **`clap-juce-extensions`**, and **Signalsmith Stretch** (MIT header-only) via `FetchContent` (or documented git submodules under `third_party/`).
- Add minimal plugin entry points (`src/PluginProcessor.h/.cpp` and `src/PluginEditor.h/.cpp`) that compile cleanly, pass silence through safely with zero allocations on the audio thread, and open a dark-studio shell window matching the baseline dimensions (`1280 × 720`) from Penpot **Board 01**.
- Add a `.gitignore` covering build outputs and IDE/OS files.
- Add a short `BUILD.md` documenting Windows prerequisites (`CMake`, `Visual Studio Build Tools` / MSVC or `Ninja`) and exact configure/build commands.

## Capabilities

### New Capabilities
- `plugin-host-shell`: Builds and loads the sampling plugin across CLAP, Standalone, and VST3 targets with a real-time-safe audio processor skeleton and a resizable dark-studio editor shell.

### Modified Capabilities
- None (first OpenSpec change in repository).

## Impact
- **New files:** `CMakeLists.txt`, `src/PluginProcessor.h`, `src/PluginProcessor.cpp`, `src/PluginEditor.h`, `src/PluginEditor.cpp`, `.gitignore`, `BUILD.md`.
- **Dependencies introduced:** `JUCE 8`, `clap-juce-extensions`, `Signalsmith Stretch` (header-only MIT).
- **Local environment note:** `cmake`, `ninja`, and MSVC (`cl.exe`) were not detected on this Windows machine during proposal prep; they must be installed before executing the build verification task.
- **Unlocks:** `T-02` (Core Data Model, Session State & Undo/Redo) and all subsequent Wave 1/2 parallel tickets.
