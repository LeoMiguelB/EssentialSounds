# Design

## Context
See [design-doc.md](../../../docs/design-doc.md) (Sections 3.2, 4.1), [use-cases.md](../../../docs/use-cases.md) (`UC-02`, `UC-08`, `UC-09`), and Penpot **Boards 01, 03, 04**.

## Decisions
1. **Immutable Snapshot Handoff to Audio Thread:**
   - `SessionState` lives on the message thread and manages a `juce::UndoManager` alongside `std::vector<Chop>`, `std::vector<WarpMarker>`, global `StretchSettings`, `PlaybackMode`, `selectedChopId`, and `InputViewConfig`.
   - On every mutation, `SessionState` builds a `std::shared_ptr<const AudioSnapshot>` containing the active `SampleAsset`, copied `Chop` list, `PlaybackMode`, and `selectedChopIndex`, and swaps it atomically (`std::atomic_store` / `std::atomic_load` on `shared_ptr` or double-buffered raw pointer reclaimed on message thread) so `VoiceEngine::processBlock` never locks or allocates.
2. **Pre-allocated Voice Pool (`VoiceEngine`):**
   - Fixed array of `16` voices pre-allocated in `prepareToPlay` (zero heap allocs during playback).
   - Pitch shifting in Feature 2 uses clean linear/cubic resampling so `VoiceEngine` stays self-contained; Feature 4 plugs `TimeStretchEngine` (`Varispeed` + `Signalsmith Stretch`) straight into the voice read path.
   - Click-free `5 ms` micro-fade on `Mono` voice stealing.
3. **Adaptive UI Components:**
   - `RotaryKnob`: Custom dark-studio rotary arc control matching the 4 ADSR knobs on Penpot **Boards 01, 03, 04** (`#16181D` ring, `#5EC2E6` arc & pointer, vertical drag, double-click reset).
   - `MidiPianoView`: Renders exact `25` (`C2–C4`), `49`, `61`, or `88` keys with base octave adjustment; highlights mapped chops and active pressed notes.
   - `QwertyKeyboardView`: Dedicated typing-keyboard caps (`A–;`, `W–P`, `Z/X` octave shift) translating key events into MIDI note-on/note-off messages routed to the processor.
4. **Default Starter Chops on Sample Load:**
   - When a sample loads and no chops exist yet, `SessionState` leaves the chop list empty or seeds a single full-sample chop at `C2` so producers can immediately audition/test playback even before Feature 3 (`timeline-chopping-and-slicing`) lands. *(Keep it super simple: seed one full-length `C2` chop on load only when empty.)*
