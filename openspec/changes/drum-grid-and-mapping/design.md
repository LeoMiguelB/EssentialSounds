# Design: Drum Grid and Manual Mapping

## Mode Switching (`Sampler | Drums`)
- Add `AppMode { Sampler, Drums }` to `SessionState` (default `Sampler`).
- Header bar renders a segmented toggle `Sampler | Drums` (matching Board 06).
- Only one mode is active and audibly triggered at a time per plugin instance. Switching modes hides/shows the workspace area (`Timeline + Chop Inspector` vs. `4×4 Drum Grid + Drum Pad Inspector`) while keeping the bottom `MIDI Piano | QWERTY` keyboard view shared.
- State for both modes stays preserved when toggling so switching back never loses loaded samples or chops.

## Data Model (RT-Safe Immutable Snapshot)
- `enum class ChokeGroup : uint8_t { None = 0, A = 1, B = 2 };`
- `struct DrumPad`:
  - `int slotIndex` (`0..15`)
  - `std::string name` (defaults to file basename without extension)
  - `std::string filePath`
  - `std::shared_ptr<const SampleAsset> asset` (decoded off the audio thread)
  - `int assignedNote` (default chromatic starting at `C2` = `36`: `36..51`, remappable via `Learn Key`)
  - `float gainDb` (default `0.0f`)
  - `float pitchSemitones` (default `0.0f`)
  - `AdsrSettings adsr`
  - `bool reverse` (default `false`)
  - `PlaybackMode playbackMode` (default `Trigger`)
  - `bool muted` (default `false`)
  - `bool soloed` (default `false`)
  - `ChokeGroup chokeGroup` (default `ChokeGroup::None`)
- Published to the audio thread inside the existing lock-free `std::atomic<std::shared_ptr<const AudioSnapshot>>` (zero allocations or locks in `processBlock`).

## Audio Engine & Choke Groups
- Each active drum voice stores `{ padIndex, chokeGroup }`.
- On note-on in `Drums` mode:
  1. Find pad matching `note` (respecting `Solo` if any pad is soloed, and skipping `Muted` pads).
  2. If the triggered pad has `chokeGroup != ChokeGroup::None`, trigger a click-free `FastFade` (~5 ms) on every other currently active voice with the **same** `chokeGroup`.
  3. Trigger the pad's decoded buffer through the voice pool (respecting `Vel: ON/OFF`, `gainDb`, `pitchSemitones`, `reverse`, `Hold | Trigger`, and `ADSR`).
- Global `Stop` / `Space` / `Enter` calls `stopAllVoices()`, silencing all drum voices cleanly.

## UI Components
- `DrumGridView`: 4×4 grid of 16 pad tiles showing key badge, pad name, filename, `M` / `S` toggles, and green `CHOKE A` / `CHOKE B` badge when assigned. Empty slots accept drag-and-drop audio files.
- `DrumPadInspectorStrip`: selected pad badge + `GAIN`, `PITCH`, 4 `RotaryKnob`s (`A`, `D`, `S`, `R`), `Reverse`, `Hold | Trigger`, `CHOKE GROUP` (`None | A | B`), `Learn Key`, and `Clear Slot`.
- Bottom keyboard (`MidiPianoView` / `QwertyKeyboardView`) highlights mapped drum keys and the currently selected pad's key; pressing a key during `Learn Key` assigns that pad to the pressed note (swapping if another pad occupies it).

## Persistence & Diagnostics
- Serialize `appMode` and all 16 `DrumPad` entries (path, name, assignedNote, gain, pitch, ADSR, reverse, playbackMode, muted, soloed, chokeGroup) into `ValueTree`/XML plugin state.
- Missing drum sample files on reload degrade gracefully without crashing and log a warning to `diagnostics.log`.
