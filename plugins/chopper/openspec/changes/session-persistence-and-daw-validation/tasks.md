# Tasks

## 1. Serialization *(Completed)*
- [x] 1.1 Implement `getStateInformation` and `setStateInformation` using `juce::ValueTree` / XML binary encoding in `src/PluginProcessor.cpp`.
- [x] 1.2 Add `preserveExistingChops` handling in `loadSampleFile` so async reload preserves restored chops and warp markers.

## 2. Build & DAW Verification *(Pending Windows Toolchain)*
- [ ] 2.1 Configure and compile `cmake -B build && cmake --build build --config Release` on Windows and fix any MSVC warnings or header include mismatches.
- [ ] 2.2 Run Standalone smoke test across `UC-01`–`UC-10` (load WAV, key badge, `Chop`/`Keyboard Mode`, MIDI `25/49/61/88` + QWERTY, ADSR knobs, `TimelineView` edit/undo, `Set Slicer`, `Arm / Live Slice`, `Varispeed` vs `Spectral`, `Spectrum Inspector` heatmap + `Ref Sine`).
- [ ] 2.3 Copy `Sampler.clap` into `C:\Program Files\Common Files\CLAP\`, scan in FL Studio 2024+, save/reopen project, and confirm full state restores cleanly with zero audio dropouts or crashes.
