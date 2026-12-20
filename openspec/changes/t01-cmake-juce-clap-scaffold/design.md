# Design

## Context
See [design-doc.md](../../../docs/design-doc.md) (Section 7) and [tickets.md](../../../docs/tickets.md) (`T-01`). This is the first code ticket (`Wave 0`), so it must stay deliberately minimal and establish clean CMake + directory conventions for Wave 1–3 parallel tickets.

## Decisions
1. **CMake `FetchContent` with pinned refs:** Use `FetchContent_Declare` with exact release tags / commit SHAs for:
   - `JUCE` (8.x tag)
   - `clap-juce-extensions` (pinned commit compatible with the chosen JUCE 8 tag)
   - `signalsmith-stretch` (pinned commit, header-only INTERFACE target)
   - *Rationale:* Zero manual SDK downloads, reproducible across developer machines, and insulates builds from minor JUCE updates breaking `clap-juce-extensions`.
2. **Plugin format targets:**
   - Enable `FORMATS VST3 Standalone` in `juce_add_plugin(...)` (plus `AU` on `APPLE`) and attach `clap_juce_extensions_plugin(...)` for the primary `CLAP` target.
   - Configure as an instrument (`IS_SYNTH TRUE`, `NEEDS_MIDI_INPUT TRUE`, `NEEDS_MIDI_OUTPUT FALSE`).
3. **Minimal source layout:**
   - `src/PluginProcessor.h` / `src/PluginProcessor.cpp` — stereo bus config, empty real-time-safe `processBlock`, stub state save/restore.
   - `src/PluginEditor.h` / `src/PluginEditor.cpp` — `1280 × 720` dark-studio shell (`#16181D`), resizable (`setResizable(true, true)`).
   - Keep `src/model/`, `src/audio/`, `src/dsp/`, `src/analysis/`, `src/io/`, `src/ui/`, and `src/workflows/` ready to be added by subsequent tickets without reorganizing `T-01`.
4. **Warning / standard flags:** C++20 (`CMAKE_CXX_STANDARD 20`, `CMAKE_CXX_STANDARD_REQUIRED ON`).

## Risks / Open Notes
- **Local Windows toolchain:** `cmake`, `ninja`, and MSVC (`cl.exe`) are not yet installed in this environment. Installing **Visual Studio Build Tools** ("Desktop development with C++") and **CMake** is required before running the build verification step.
- **JUCE 8 + `clap-juce-extensions` coupling:** First build must confirm the pinned pair compiles cleanly together; adjust only the pinned commit SHAs if a JUCE 8 API rename occurs.
- **CLAP host smoke test:** Manual verification in FL Studio 2024+ (loading the generated `.clap` file) confirms real DAW compatibility alongside the Standalone target.
