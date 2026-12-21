# Spec: plugin-host-shell

## Purpose
Provides the cross-platform plugin build and host shell so the sampler compiles to CLAP (primary), Standalone, and VST3 targets and loads cleanly with a safe audio processor and baseline editor window.

## ADDED Requirements

### Requirement: Multi-Target Plugin Build
The project build system SHALL compile the plugin from a single C++20 CMake configuration into `CLAP`, `VST3`, and `Standalone` targets (and `AU` when configured on macOS), with `JUCE 8`, `clap-juce-extensions`, and `Signalsmith Stretch` pinned to explicit tags or commit hashes.

#### Scenario: Clean CMake configure and build
- **WHEN** a developer configures and builds the repository with CMake and a C++20 toolchain
- **THEN** the build produces a `.clap` bundle, a `.vst3` bundle, and a runnable Standalone executable without manual dependency edits

#### Scenario: Signalsmith Stretch header availability
- **WHEN** source files include `"signalsmith-stretch.h"`
- **THEN** the header resolves via the pinned target include path with no separate link step required

### Requirement: Real-Time Safe Empty Processor
The plugin processor SHALL initialize as a stereo instrument accepting MIDI input and produce clean, artifact-free silence when no sample is loaded, without performing heap allocations, file I/O, or blocking locks inside `processBlock`.

#### Scenario: Processing audio with no sample loaded
- **WHEN** the host calls `processBlock` with any supported sample rate and buffer size
- **THEN** all output channels are cleared to zero cleanly with no crashes or NaN values

### Requirement: Baseline Dark-Studio Editor Shell
The plugin editor SHALL open a clean dark-studio window (`#16181D` background) sized to `1280 × 720` matching the baseline Penpot wireframes, and SHALL support resizing down to a usable minimum without crashing.

#### Scenario: Opening the Standalone app or plugin UI
- **WHEN** a user launches the Standalone executable or opens the `.clap` plugin UI in a DAW (e.g., FL Studio 2024+)
- **THEN** the editor renders at `1280 × 720` with the dark-studio background and minimal placeholder title text indicating the plugin is loaded
