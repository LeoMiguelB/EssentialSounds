# Change: Drum Grid and Manual Mapping (`drum-grid-and-mapping`)

## Why
Producers want a simple, keyboard-first way to load one-shot drum samples onto a familiar fixed grid and play them with either a MIDI keyboard or QWERTY keyboard—without switching to a completely different sampler plugin. Keeping **Sampler** and **Drums** as one active mode per instance keeps the UI focused while letting FL Studio users open a second instance whenever they want chops and drums on separate mixer tracks.

## What Changes
- Add a top-level **`Sampler | Drums`** mode toggle in the header bar (one active mode at a time per plugin instance).
- Add a fixed **4×4 (16-slot) drum grid** view (**Board 06**) supporting drag-and-drop loading of `WAV`, `FLAC`, `MP3`, and `AIFF` one-shot samples onto pads (or keys).
- Add manual key mapping via **`Learn Key`** (MIDI or QWERTY) and **`Clear Slot`** to empty a pad.
- Add per-pad controls in the inspector strip: **`GAIN`**, **`PITCH`**, 4 rotary **ADSR** knobs (`A`, `D`, `S`, `R`), **`Reverse`**, **`Hold | Trigger`**, **Mute (`M`) / Solo (`S`)**, and **`Choke Group` (`None | A | B`)**.
- Add real-time-safe **choke group** voice cutoff in the audio engine (`A` and `B` cut off other active voices in the same group with a short click-free fade; `None` never chokes or gets choked).
- Persist all 16 pad file paths, key mappings, and per-pad settings (including choke group, mute, and solo) in plugin state.
- Add unit tests pinning down pad loading/mapping state, choke group voice behavior, and serialization.

## Non-Goals
- Running Sampler chops and Drum pads simultaneously inside a single plugin instance.
- Multi-output DAW mixer routing per drum pad.
- Built-in step sequencer (FL Studio's Piano Roll / Channel Rack handles sequencing).
- Custom named choke groups beyond `None | A | B`.

## Companion References
- Wireframe: Penpot **Board 06 (`06 - Drums View (16-Slot Grid + MIDI / QWERTY)`)**
- Use Case: `docs/use-cases.md` (`UC-11`)
- User Manual: `docs/USER-MANUAL.md` (Section `3.K`)
