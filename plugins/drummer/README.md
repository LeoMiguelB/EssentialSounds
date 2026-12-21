# Drummer

**Drummer** is a focused, keyboard-first 16-slot drum kit instrument inside the **EssentialSounds** monorepo (`CLAP`, `VST3`, `Standalone`).

## Features
- **Fixed 4×4 (16-Slot) Drum Grid:** Drag & drop `WAV`, `FLAC`, `MP3`, or `AIFF` one-shots onto any pad, or use the native OS **`Load Pad`** picker.
- **Pad Renaming & Reordering:** Editable `PAD NAME` box (or double-click any pad to rename) and drag-and-drop pad swapping while keeping slot keys aligned.
- **Per-Pad Controls:** `GAIN`, `PITCH`, 4 rotary **ADSR** knobs, `Reverse`, `Hold | Trigger`, **Mute (`M`) / Solo (`S`)**, **`Learn Key`**, **`Clear Slot`**, and **`Choke Group` (`None | A | B`)**.
- **Adaptive Keyboards:** Switch between **MIDI Piano (`25 / 49 / 61 / 88` keys)** and **QWERTY Piano-Row** (`A–;`, `W–P`, `Z/X`), with **`Vel: ON/OFF`**.
- **Zero-Latency Audio Engine:** 8-voice pool with click-free ~5 ms choke cutoff and global `Stop` (`Space` / `Enter`).
- **Full Persistence:** Saves and restores all 16 pad paths, names, keys, parameters, choke groups, mute/solo, velocity toggle, view config, and last browsed folder.

## Outputs
- `build\plugins\drummer\Drummer_artefacts\Release\CLAP\Drummer.clap`
- `build\plugins\drummer\Drummer_artefacts\Debug\Standalone\Drummer.exe`
