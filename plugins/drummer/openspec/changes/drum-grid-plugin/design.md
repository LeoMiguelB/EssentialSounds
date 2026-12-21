# Design: Standalone Drummer Plugin

## Architecture
- `plugins/drummer/` is a self-contained CMake subproject wired into the root `EssentialSounds` `CMakeLists.txt` via `add_subdirectory(plugins/drummer)`.
- Builds `Drummer.clap`, `Drummer.vst3`, and `Drummer.exe` (plus `AU` on macOS).
- Zero coupling back to `plugins/chopper/`.

## State Model (`DrummerState`)
- Fixed `std::array<DrumPad, 16>` (`C2..D#3` = MIDI `36..51` default).
- `selectedDrumPad` (`0..15`), `velocitySensitive` (`bool`, default `true`), `inputViewConfig` (`MidiPiano | Qwerty`, `25/49/61/88`, `baseOctave`), `lastFolder`.
- Published to the audio thread via lock-free `std::atomic<std::shared_ptr<const DrummerSnapshot>>`.

## Audio Engine (`DrumVoiceEngine`)
- 8-voice pool with punchy, zero-latency Varispeed playback (`pitchSemitones`, `gainDb`, `reverse`, `ADSR`, `Hold | Trigger`).
- Lock-free **Choke Groups (`None | A | B`)**: triggering a pad in `A` or `B` triggers a ~5 ms click-free `FastFade` on all other active voices in the same group.
- Respects `Mute` and `Solo` (`anyDrumSoloed`) and `Vel: ON/OFF`.
- `stopAllVoices()` fades out all active voices cleanly.

## UI
- `DrummerHeaderBar`: brand mark, kit/pad count badge, **`Load Pad`** (native OS picker), **`Vel: ON/OFF`**, **`MIDI Piano | QWERTY`**, **`25 | 49 | 61 | 88`**.
- `DrumGridView`: 4×4 pad grid with drag-and-drop audio loading, drag-to-reorder pad swap, double-click rename, `M`/`S`, and green `CHOKE A`/`CHOKE B` badges.
- `DrumPadInspectorStrip`: editable `PAD NAME`, `GAIN`, `PITCH`, 4 rotary ADSR knobs, `Reverse`, `Hold | Trigger`, `CHOKE GROUP` (`None | A | B`), `Learn Key`, `Clear Slot`.
- Bottom keyboard: shared `MidiPianoView` / `QwertyKeyboardView` highlighting mapped drum pads and supporting `Learn Key` capture.
