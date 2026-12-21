# Tasks: Standalone Drummer Plugin

## 1. Project Scaffold & OpenSpec
- [x] 1.1 Initialize `plugins/drummer/openspec/` and propose `drum-grid-plugin`.
- [x] 1.2 Create `plugins/drummer/CMakeLists.txt` and wire into root `EssentialSounds` `CMakeLists.txt`.

## 2. Audio, State & UI Implementation
- [x] 2.1 Implement `DrummerTypes.h`, `DrummerState.h/.cpp` (lock-free `DrummerSnapshot`, swap, remap, clear), and `DrumVoiceEngine.h/.cpp` (`Choke Group A/B/None`, `Mute`/`Solo`, `Vel: ON/OFF`).
- [x] 2.2 Reuse/copy self-contained helpers (`SampleAsset.h`, `DiagnosticsLog`, `AudioFileLoader`, `RotaryKnob`, `MidiPianoView`, `QwertyKeyboardView`, `DrumGridView`, `DrumPadInspectorStrip`) into `plugins/drummer/src/`.
- [x] 2.3 Implement `DrummerHeaderBar`, `DrummerAudioProcessor`, and `DrummerAudioProcessorEditor` (native OS `Load Pad`, XML persistence, global `Space`/`Enter`/`Esc` shortcuts).

## 3. Clean Separation from Chopper
- [x] 3.1 Remove `AppMode::Drums`, `DrumGridView`, `DrumPadInspectorStrip`, and the `Sampler | Drums` toggle from `plugins/chopper/`.
- [x] 3.2 Update root `README.md` to list both **Chopper** and **Drummer**.

## 4. Integration Tests & Verification
- [x] 4.1 Create `plugins/drummer/tests/DrummerTests.cpp` covering 16-slot layout, choke groups `A`/`B`/`None`, `Mute`/`Solo`, `Vel: ON/OFF`, `Learn Key` swap, rename, `swapDrumPads`, `Clear Slot`, global `Stop`, and XML persistence.
- [x] 4.2 Update `plugins/chopper/tests/SamplerTests.cpp` after removing Drums mode from Chopper.
- [x] 4.3 Validate OpenSpec, build both `Chopper` and `Drummer` (Release CLAP + Debug Standalone), and run `ctest`.
