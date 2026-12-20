# Tasks: Drum Grid and Manual Mapping

## 1. State Model & Serialization (Medium)
- [x] 1.1 Add `AppMode` (`Sampler | Drums`), `ChokeGroup` (`None | A | B`), and `DrumPad[16]` to `SessionTypes.h` / `SessionState.h/.cpp`, published inside `AudioSnapshot`.
- [x] 1.2 Add `ValueTree`/XML serialization & deserialization for `appMode` and all 16 drum pads in `PluginProcessor.cpp` (graceful handling for missing files).

## 2. Audio Engine & Choke Groups (Medium)
- [x] 2.1 Route `Drums` mode note-on/off through `VoiceEngine` (respecting `Mute`, `Solo`, `Vel: ON/OFF`, `Gain`, `Pitch`, `ADSR`, `Reverse`, `Hold | Trigger`).
- [x] 2.2 Implement lock-free choke group voice cutoff (`A` / `B` trigger ~5 ms click-free `FastFade` on other active voices in the same group; `None` ignored).
- [x] 2.3 Reuse `AudioFileLoader` for async per-pad decoding off the audio thread and log pad triggers/loads/chokes to `DiagnosticsLog`.

## 3. UI Views & Interaction (Low + Medium)
- [x] 3.1 Add `Sampler | Drums` segmented toggle to `HeaderBar` and wire workspace view switching in `PluginEditor`.
- [x] 3.2 Implement `DrumGridView` (4×4 grid matching Board 06: key badge, name, filename, `M`/`S`, `CHOKE A`/`CHOKE B` badge, drag-and-drop loader).
- [x] 3.3 Implement `DrumPadInspectorStrip` (`GAIN`, `PITCH`, 4 `RotaryKnob`s, `Reverse`, `Hold | Trigger`, `CHOKE GROUP` `None | A | B`, `Learn Key`, `Clear Slot`).
- [x] 3.4 Highlight mapped drum keys & selected pad key on `MidiPianoView` and `QwertyKeyboardView`, and wire `Learn Key` note capture.

## 4. Verification, Integration/System Tests & Builds
- [x] 4.1 Update `tests/SamplerTests.cpp` (integration/system test suite) to cover `Drums` mode end-to-end: `AppMode` switching (`Sampler | Drums`), async pad file loading, `Learn Key` mapping/swap, `Mute`/`Solo`, `Choke Group A/B/None` voice cutoff, `Vel: ON/OFF`, global `Stop` silencing drum voices, and XML plugin state round-trip persistence.
- [x] 4.2 Rebuild both Debug `Sampler.exe` and Release `Sampler.clap` (symlink target) and run `ctest -C Release --output-on-failure`.
