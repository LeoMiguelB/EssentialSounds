<p align="center">
  <img src="assets/chopper-icon.png" alt="Chopper Logo" width="128" height="128" />
</p>

# Chopper

**Chopper** is a keyboard-first, CLAP-first sampling and drum instrument built in **C++20 / JUCE 8** (`CLAP`, `VST3`, `Standalone`). It is designed for chopping full audio tracks, playing them with either a **MIDI piano (`25 / 49 / 61 / 88` keys)** or **computer (QWERTY) keyboard**, reading bass/chord/melody notes via a built-in spectrogram, and building kits on a **4×4 (16-slot) drum grid**.

> **Core rule:** You stay in control. Loading a sample never secretly warps or syncs it to your DAW tempo.

---

## Features

### Sampler Mode
- **No-Sync Sample Loading:** Drag & drop or browse `WAV`, `FLAC`, `MP3`, or `AIFF` files decoded off the audio thread at original tempo and pitch.
- **Background Key Detection:** Zero-dependency `ChromaKeyDetector` (`juce::dsp::FFT` + Krumhansl-Schmuckler) displays a non-blocking `KEY` badge.
- **Unified Timeline:** Monochrome waveform with inline draggable **Beat / Warp Grid** markers (`Warp Lock` toggle), editor slicing/trimming, zoom/scrub, Undo/Redo, and **real-time active chop highlighting** with live playhead tracking.
- **Chopping Workflows:**
  - **`Set Slicer`** — BPM-locked bar/beat slicing (`2 Bars` to `1/16`) or equal count (`4`, `8`, `16`, `32`) with single-step undo.
  - **`Arm / Live Slice`** — Play-and-tap slicing while listening (`Tap-to-Start` & `Hold-to-Record`). Auto-disarms when entering `Keyboard Mode`.
  - **Precision Editing** — Double-click to slice, drag edges to trim, `Delete`/`Backspace`, `Ctrl+B` at playhead.
- **Chop Playback & Shaping:**
  - **`Chop Mode` vs. `Keyboard Mode`** — Trigger one chop per key or play the selected chop chromatically across the entire keyboard.
  - **Per-Chop Controls** — `GAIN`, `PITCH`, 4 rotary **ADSR** knobs, `Reverse`, `Hold | Trigger`, `Mono | Poly`, **`END BEHAVIOR` (`Region | Play Thru`)**, and `Learn Key`.
  - **Global Pitch & Stretching** — Global **`PITCH`** (`-24` to `+24 st`) and **`STRETCH`** via **`Spectral`** (Signalsmith Stretch — preserves chop length) or **`Varispeed`** (classic tape/MPC).
  - **Velocity Toggle (`Vel: ON/OFF`)** — Switch between velocity-sensitive dynamics and constant full amplitude.
- **Spectrum Inspector (Wave Candy-Style):**
  - Toggleable static high-resolution pixel-raster FFT spectrogram (`Bass | Mid | Top | Full` presets with zero recomputation).
  - Recall-biased **`Note Guide`** overlay, hover `Note · Hz · cents` readout, and click-hold **`Ref Sine`** pitch auditioning.
  - Playhead follows both internal `Play`/`Stop` transport **and** live DAW playlist MIDI / keyboard playback.

### Drums Mode
- Top-level **`Sampler | Drums`** switch (one active mode per plugin instance; open another instance in FL Studio for chops + drums on separate mixer tracks).
- Fixed **4×4 (16-slot) drum grid** with drag-and-drop one-shot loading (`WAV`, `FLAC`, `MP3`, `AIFF`).
- **Drag-and-drop pad reordering** (swaps pad contents while keeping slot keys aligned).
- **Pad renaming** (editable `PAD NAME` box or double-click any pad).
- Per-pad **`GAIN`**, **`PITCH`**, **ADSR** knobs, `Reverse`, `Hold | Trigger`, **Mute (`M`) / Solo (`S`)**, **`Learn Key`**, **`Clear Slot`**, and **`Choke Group` (`None | A | B`)**.

### Host & Workflow Integration
- **Global Shortcuts** (both MIDI & QWERTY modes): `Space` = Play/Stop (+ reset & silence all voices), `Enter` = Stop, `←`/`→` = scrub, `↑`/`↓` or `[`/`]` = prev/next chop, `+`/`-`/`Ctrl+0` = zoom, `Ctrl+B` = slice, `Ctrl+R` = Arm, `Ctrl+G` = Set Slicer, `Ctrl+L` = Loop, `Tab` = Chop/Keyboard, `Ctrl+Z`/`Y` = Undo/Redo, `Esc` = cancel.
- **Full Session Persistence:** Saves and restores `appMode`, chops (including `END BEHAVIOR`), warp markers, stretch/BPM/velocity settings, and all 16 drum pads (accepts legacy `SamplerSession` saves too).
- **Diagnostics Log:** RT-safe lock-free ring-buffer logger written to `%APPDATA%\Chopper\diagnostics.log`.

---

## Documentation
- [User Manual (Beginner-Friendly Guide)](docs/USER-MANUAL.md)
- [Build Instructions (Windows)](BUILD.md)
- [Design Document](docs/design-doc.md)
- [Use Cases (`UC-01` – `UC-11`)](docs/use-cases.md)
- [User Workflow Diagram](docs/user-workflow.md)
- [OpenSpec Feature Roadmap](docs/tickets.md)

---

## Building & Testing (Windows)

Prerequisites: **CMake**, **Ninja** (optional), and **Visual Studio 2022 Build Tools** (`VCTools` workload). See [BUILD.md](BUILD.md) for `winget` commands.

```powershell
# Configure
cmake -S . -B build

# Build Release CLAP plugin & tests
cmake --build build --config Release --target SamplingPlugin_CLAP SamplerTests

# Run integration/system test suite
ctest --test-dir build -C Release --output-on-failure

# Build Debug Standalone executable
cmake --build build --config Debug --target SamplingPlugin_Standalone
```

Outputs:
- `build\SamplingPlugin_artefacts\Release\CLAP\Chopper.clap`
- `build\SamplingPlugin_artefacts\Debug\Standalone\Chopper.exe`

### FL Studio CLAP Symlink (Admin PowerShell)
```powershell
New-Item -ItemType SymbolicLink -Path "C:\Program Files\Common Files\CLAP\Chopper.clap" -Target "$PWD\build\SamplingPlugin_artefacts\Release\CLAP\Chopper.clap"
```

---

## Stack
- **C++20** · **CMake**
- **JUCE 8** (`8.0.18-security`)
- **clap-juce-extensions**
- **Signalsmith Stretch** (`1.4.0`)
