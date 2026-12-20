# Proposal

## Why
Once a sample is loaded, producers need to actually play, audition, and shape chops using their preferred hardware—whether a MIDI piano (`25`/`49`/`61`/`88` keys) or a computer/QWERTY keyboard (**UC-02**, **UC-08**, **UC-09**, Penpot **Boards 01, 03, 04**). This feature also establishes the core session model (`Chop`, `WarpMarker`, `StretchSettings`, `InputViewConfig`, `UndoManager`, and lock-free snapshot handoff) that Features 3 and 4 build upon.

## What Changes
- Add the core session state model (`src/model/SessionTypes.h`, `src/model/SessionState.h/.cpp`) with `Chop`, `WarpMarker`, `StretchSettings`, `InputViewConfig`, `UndoManager`-backed mutations, and immutable snapshot publication to the audio thread.
- Add a real-time safe `VoiceEngine` (`src/audio/VoiceEngine.h/.cpp`) supporting `Chop Mode` and `Keyboard Mode`, Start/End bounds, Gain, Pitch, Reverse, 4-stage ADSR envelope, `Hold` vs. `Trigger`, and `Mono` (choking previous chop) vs. `Poly`.
- Add adaptive input views:
  - `MidiPianoView` (`src/ui/MidiPianoView.h/.cpp`) configurable to `25`, `49`, `61`, or `88` keys with base octave shift, live key highlight, and `Keyboard Mode` chromatic display.
  - `QwertyKeyboardView` (`src/ui/QwertyKeyboardView.h/.cpp`) displaying dedicated piano-row typing caps (`A–;`, `W–P`, `Z/X` octave shift) matching Penpot **Board 03**.
- Add `ChopInspectorStrip` (`src/ui/ChopInspectorStrip.h/.cpp`) + `RotaryKnob` (`src/ui/RotaryKnob.h/.cpp`) matching Penpot **Board 01** (Start/End, Gain, Pitch, 4 rotary arc ADSR knobs, Reverse, Hold/Trigger, Mono/Poly, Learn Key placeholder, muted `Stretch Override: Inherit Global` slot).
- Activate `Undo`/`Redo`, `MIDI Piano | QWERTY`, and `25 | 49 | 61 | 88` controls in `HeaderBar`, and add `Chop Mode | Keyboard Mode` + transport shell in `Toolbar`.

## Capabilities

### New Capabilities
- `chop-playback-and-keyboard`: Core chop data/undo model, real-time safe playback in `Chop Mode` and `Keyboard Mode`, per-chop fundamental shaping controls, and adaptive MIDI/QWERTY keyboard views.

### Modified Capabilities
- None.

## Impact
- **New files:** `src/model/SessionTypes.h`, `src/model/SessionState.h/.cpp`, `src/audio/VoiceEngine.h/.cpp`, `src/ui/RotaryKnob.h/.cpp`, `src/ui/ChopInspectorStrip.h/.cpp`, `src/ui/MidiPianoView.h/.cpp`, `src/ui/QwertyKeyboardView.h/.cpp`, `src/ui/Toolbar.h/.cpp`.
- **Modified files:** `CMakeLists.txt`, `src/ui/HeaderBar.h/.cpp`, `src/PluginProcessor.h/.cpp`, `src/PluginEditor.h/.cpp`.
- **Unlocks:** `timeline-chopping-and-slicing` (Feature 3) and `warp-grid-and-time-stretching` (Feature 4).
