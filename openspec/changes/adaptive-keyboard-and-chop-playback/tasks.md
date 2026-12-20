# Tasks

## 1. Core State & Audio Engine *(Medium)*
- [x] 1.1 Create `src/model/SessionTypes.h` defining `WarpMarker`, `StretchAlgorithm`, `StretchSettings`, `PlaybackMode`, `ChopPlaybackBehavior`, `VoiceMode`, `Chop`, `InputViewMode`, `InputViewConfig`, and `AudioSnapshot`.
- [x] 1.2 Implement `src/model/SessionState.h` and `src/model/SessionState.cpp` with `juce::UndoManager` mutations (CRUD, remap/swap, per-chop edits, undo/redo) and immutable snapshot publication.
- [x] 1.3 Implement `src/audio/VoiceEngine.h` and `src/audio/VoiceEngine.cpp` (pre-allocated 16-voice pool, `Chop Mode` + `Keyboard Mode`, Start/End, Gain, Pitch, Reverse, 4-stage ADSR, `Hold`/`Trigger`, `Mono`/`Poly`, click-free voice stealing).

## 2. Parallel UI Components *(Helium Low)*
- [x] 2.1 Implement `src/ui/RotaryKnob.h` and `src/ui/RotaryKnob.cpp` matching the rotary arc ADSR knobs on Penpot **Boards 01, 03, 04**.
- [x] 2.2 Implement `src/ui/ChopInspectorStrip.h` and `src/ui/ChopInspectorStrip.cpp` matching Penpot **Board 01** (selected chop badge, Start/End, Gain, Pitch, 4 rotary ADSR knobs, Reverse, Hold/Trigger, Mono/Poly, Learn Key hook, muted `Stretch Override: Inherit Global` slot).
- [x] 2.3 Implement `src/ui/MidiPianoView.h` and `src/ui/MidiPianoView.cpp` (`25`/`49`/`61`/`88` keys, base octave shift, live highlights, `Keyboard Mode` chromatic labels).
- [x] 2.4 Implement `src/ui/QwertyKeyboardView.h` and `src/ui/QwertyKeyboardView.cpp` (dedicated `A–;`, `W–P`, `Z/X` octave shift caps matching Penpot **Board 03**).
- [x] 2.5 Implement `src/ui/Toolbar.h` and `src/ui/Toolbar.cpp` (`Chop | Keyboard Mode`, placeholder slots for `Arm / Live Slice`, `Set Slicer`, `Warp Lock`, `Stretch` + `Varispeed|Spectral`, and transport buttons).

## 3. Wiring & Verification *(Medium)*
- [x] 3.1 Upgrade `HeaderBar` callbacks for `Undo`/`Redo`, `MIDI Piano | QWERTY`, and `25 | 49 | 61 | 88`.
- [x] 3.2 Wire `SessionState`, `VoiceEngine`, `Toolbar`, `ChopInspectorStrip`, `MidiPianoView`, and `QwertyKeyboardView` into `PluginProcessor` / `PluginEditor` and update `CMakeLists.txt`.
- [ ] 3.3 Verify build & manual checks (once Windows toolchain is installed): trigger chops via MIDI & QWERTY, switch `25/49/61/88` & `QWERTY`, test `Mono`/`Poly`, `Hold`/`Trigger`, `Reverse`, rotary ADSR knobs, `Undo`/`Redo`, and `Keyboard Mode`.
