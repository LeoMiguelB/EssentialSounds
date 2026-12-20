# Sampling Plugin Design Document

**Document Status:** Draft v1.1 (Technology Stack Locked)  
**Target Format:** CLAP primary (`VST3` / `AU` / `Standalone` enabled via CMake target flags at near-zero extra effort)  
**Stack:** C++20 · CMake · JUCE 8 · `clap-juce-extensions`  
**Companion Docs:** [user-workflow.md](./user-workflow.md) · [use-cases.md](./use-cases.md)

---

## 1. Product Vision & Principles
This plugin is a **low-friction, piano-first sampling instrument** built for producers who want creative control rather than black-box automation.

Core design principles:
1. **Manual control over forced magic:** Never auto-sync tempo on load; skip "Find Samples" and "Set Random" guesswork.
2. **Keyboard-first ergonomics:** Built explicitly for MIDI piano users (25 / 49 / 61 / 88 keys) and computer/QWERTY keyboard users—not just 16/32-pad controllers.
3. **Stretching as both utility and texture:** Time-stretching isn't only about transparent BPM matching; distinct algorithms (starting with Varispeed and Spectral smear) are first-class sound-design tools.
4. **One unified timeline:** Beat/warp markers, chop markers, and (when toggled on) the low-end bass spectrogram all align on a single horizontal time axis.
5. **Fast, lightweight analysis:** Prefer transparent, low-CPU DSP (LibKeyFinder + FFT spectrogram + recall-biased peak tracking) over heavy neural stem separation.

---

## 2. Scope Matrix (MVP vs. Deferred / Out of Scope)

### Included in MVP
| Area | Feature | Notes |
| :--- | :--- | :--- |
| **Plugin Format** | CLAP | Primary target; free wrapper formats optional later |
| **Timeline** | Unified monochrome waveform timeline | Warp markers + chop markers on one canvas; lockable warp layer |
| **Tempo & Texture** | Manual global time-stretch | No auto-sync on load; no dedicated 0.5x/2x buttons |
| **Stretch Engines** | `Varispeed` + `Spectral` (phase vocoder) | Behind a swappable `TimeStretchEngine` interface |
| **Chopping** | Play-and-Tap (`Arm / Live Slice`), Editor Chopping, `Set Slicer` | Undo/redo included |
| **Input & Views** | Adaptive MIDI Piano view (25/49/61/88) + dedicated QWERTY view | Piano-row typing layout (`A-W-S-E-D...`) |
| **Mapping** | Default chromatic mapping + manual remap / Key Learn | Supports custom drum layouts or skipping broken keys |
| **Per-Chop Controls** | Start/End, Gain, ADSR (rotary knobs), Pitch, Reverse, Hold/Trigger, Mono/Poly | Data model designed to allow optional per-chop stretch override |
| **Performance Modes** | `Chop Mode` + `Keyboard Mode` | Works identically on MIDI piano and QWERTY |
| **Key Analysis** | Background global key detection (`LibKeyFinder`) | Non-blocking display on load |
| **Spectrum Inspector** | Toggleable Wave Candy-style high-res FFT spectrogram drawer | Static high-res FFT bands, intensity heatmap backdrop, switchable range presets (`Bass` / `Mid` / `Top` / `Full`), recall-biased note-guide overlay, hover readout (note/Hz/cents), optional reference sine |
| **Drums Mode** | Fixed 4×4 (16-slot) drum grid *(Board 06 wireframe approved)* | Top-level `Sampler \| Drums` mode switch (one active mode per instance); drag-drop WAV/FLAC/MP3/AIFF one-shots, manual `Learn Key`, per-pad Gain/Pitch/ADSR/Reverse/Hold-or-Trigger/Mute/Solo, and **`Choke Group` (`None \| A \| B`)** |

### Deferred (Post-MVP / Only If Low-Cost)
- **Additional stretch algorithms:** `WSOLA / Time-Domain` (e.g., SoundTouch) and `Granular` engines plugged into `TimeStretchEngine`.
- **Per-chop time-stretch override UI:** Data model supports it from day one; UI control comes once global stretch is solid.
- **Spectral smear / window tuning control:** Expose FFT window/overlap character directly for creative texture control.
- **Key-confidence weighting (Layer 3) on Bass Guide:** Highlight in-key sustained peaks slightly brighter using LibKeyFinder's result.
- **1:1 slice-to-key visual color mapping:** Revisit only if trivial to add later.
- **Per-chop filter, EQ, FX, and custom named choke groups** *(fixed `None | A | B` choke groups are included in Drums Mode)*.

### Explicitly Out of Scope
- Frequency-colored waveforms (RGB lows/mids/highs).
- `Find Samples` / automatic hit detection autoset.
- `Set Random` autoset.
- Automatic BPM sync on load.
- Dedicated half-time / double-time correction buttons.
- Per-chop multi-output DAW mixer routing.
- Neural stem separation (e.g., Demucs/Spleeter) and automatic MIDI bass transcription.

---

## 3. Core Architecture & Data Model

### 3.1 Conceptual Component Diagram

```mermaid
flowchart LR
    UI["UI Layer: Unified Timeline, Adaptive Keyboard View, Bass Inspector"]
    STATE["Session State: Sample Buffer, Warp Grid, Chops, Undo Stack"]
    ANALYZE["Offline Analysis Thread: LibKeyFinder, FFT Spectrogram & Bass Guide"]
    ENGINE["Audio Engine: Voice Manager, ADSR, TimeStretchEngine, Reference Sine"]
    HOST["CLAP Host: MIDI Events, Audio Buffer, Transport"]

    HOST --> ENGINE
    UI <--> STATE
    STATE --> ANALYZE
    ANALYZE --> UI
    STATE --> ENGINE
    ENGINE --> HOST
```

### 3.2 Core Data Structures (Language-Agnostic)
- **`SampleAsset`**: Decoded PCM buffer, sample rate, duration, detected key (nullable while analyzing), cached low-frequency spectrogram frames.
- **`WarpMarker`**: `{ samplePos, beatPos }` list defining the inline manual beat grid.
- **`StretchSettings`**:
  - `algorithm`: `Varispeed | Spectral` (extensible to `WSOLA | Granular`)
  - `ratio`: floating-point stretch factor (1.0 = original speed)
- **`Chop`**:
  - `id`: unique identifier
  - `startSample`, `endSample`: bounds within `SampleAsset`
  - `assignedNote`: MIDI note number (default chromatic, overridable via remap/Key Learn)
  - `gainDb`: float
  - `adsr`: `{ attackMs, decayMs, sustain, releaseMs }`
  - `pitchSemitones`: float (coarse + optional fine)
  - `reverse`: bool
  - `playbackMode`: `Hold | Trigger`
  - `voiceMode`: `Mono | Poly`
  - `stretchOverride`: optional `StretchSettings` (null inherits global)
- **`InputViewConfig`**:
  - `mode`: `MidiPiano | Qwerty`
  - `midiKeyCount`: `25 | 49 | 61 | 88`
  - `baseOctave`: int

---

## 4. DSP & Analysis Building Blocks

### 4.1 Pluggable `TimeStretchEngine`
All stretching flows through a small common interface (`reset()`, `setRatio()`, `setPitch()`, `process()`):
- **Varispeed / Repitch (MVP):** Simple high-quality interpolation resampling (e.g., cubic or windowed sinc). Near-zero CPU, classic tape/MPC sound.
- **Spectral / Phase Vocoder (MVP):** **Signalsmith Stretch** (C++, MIT license) is the leading candidate—modern, clean, permissive license, real-time capable, and naturally produces a lush smeared texture at extreme stretch ratios.
- **Future plugins:** `SoundTouch` (WSOLA, LGPL) and a lightweight custom `Granular` engine can drop in later without refactoring the voice manager.

### 4.2 Key Detection
- **LibKeyFinder** (C++, GPL — *note licensing check below*): Runs on a background thread immediately after sample load so the UI and audio thread never stall.

### 4.3 Wave Candy-Style Spectrum Inspector & Recall-Biased Note Guide
- **High-resolution intensity spectrogram (heatmap):** Uses a **static high-resolution FFT band count** (no user-facing band-count slider needed) so individual semitones and harmonics render as crisp horizontal lines, colored/brightened by energy intensity (quiet floor → mid energy → bright peaks), with sharp transients appearing naturally as vertical stripes.
  - *Note:* This applies strictly to the toggleable Spectrum Inspector drawer. The main Unified Timeline waveform remains **monochrome** (no RGB frequency coloring).
  - *Visual reference for implementers:* See [wave-candy-spectrogram.png](./reference/wave-candy-spectrogram.png). The Penpot wireframe (**Board 02**) uses simplified vector bars strictly as a **layout placeholder**—the real implementation must render a dense, continuous pixel-level FFT spectrogram raster (log-frequency Y-axis, purple/blue → red/orange → yellow/white energy ramp, granular horizontal harmonic traces, and vertical transient stripes).
- **Switchable frequency-range presets (replacing bass-only lock-in):**
  - **`Bass`** (e.g., `20 – 250 Hz`) — bass fundamentals & sub movement.
  - **`Mid`** (e.g., `150 – 1,200 Hz`) — chords, keys, guitars, vocal fundamentals.
  - **`Top`** (e.g., `800 – 6,000 Hz`) — top-line melodies, leads, upper harmonics.
  - **`Full`** (optional overview across the whole audible range).
- **Note Guide overlay (Layer 1 + Layer 2):**
  1. **Per-frame spectral peak tracking:** Identify strongest local maxima within the currently viewed band and map frequency to nearest semitone.
  2. **Light sustain / fundamental check:** Slightly suppress ultra-brief sweeps/octave jumps, **deliberately tuned for high recall** (better to highlight an extra transient peak than omit a real note).
- **Why heatmap + guide together:** The raw intensity spectrogram stays clearly visible behind the guide overlay, giving producers immediate visual forgiveness and trust—if an estimated highlight is slightly off, the true harmonic band is right there underneath to read directly.
- **Hover readout:** Converts cursor Y-position (log-frequency) to `Note Name + Octave`, `Hz`, and `cents` deviation from equal temperament.
- **Optional reference sine:** Lightweight real-time oscillator triggered while clicking/holding on the spectrogram.

---

## 5. Non-Functional Requirements
- **Real-time safety:** Zero heap allocations, file I/O, or locks on the audio thread. Analysis (LibKeyFinder, FFT spectrogram, Bass Guide) runs strictly off the audio thread.
- **Latency & responsiveness:** Play-and-Tap marker creation and key triggering must feel immediate during playback.
- **Licensing awareness (to confirm before coding):**
  - `Signalsmith Stretch`: MIT (permissive).
  - `LibKeyFinder`: GPLv3 (fine for open-source/personal projects; if you ever plan a closed-source commercial release, swap for a simple MIT/DIY Krumhansl-Schmuckler chromagram estimator).

---

## 6. Recommended Implementation Milestones
1. **Milestone 1 — Core Skeleton:** CLAP plugin host shell, sample load (no auto-sync), monochrome waveform view, basic `Chop Mode` playback + ADSR.
2. **Milestone 2 — Adaptive Input & Chopping:** MIDI (25/49/61/88) + QWERTY views, Editor Chopping + Undo/Redo, `Set Slicer`, Play-and-Tap (`Arm / Live Slice`), manual remap / Key Learn.
3. **Milestone 3 — Stretch & Timeline Polish:** Unified inline Warp Markers (with lock toggle), `TimeStretchEngine` with `Varispeed` + `Spectral` (global first, optional per-chop hook), `Keyboard Mode`.
4. **Milestone 4 — Analysis & Bass Inspector:** Background `LibKeyFinder` indicator, toggleable Wave Candy low-end spectrogram drawer, hover readout, recall-biased Bass Guide overlay, optional reference sine.

---

## 7. Technology Stack & Tradeoff Summary

### Locked-In Stack
| Layer | Choice | License | Rationale |
| :--- | :--- | :--- | :--- |
| **Language & Build** | C++20 + CMake | — | Zero-FFI native integration with our C++ DSP/analysis libraries |
| **Plugin Framework** | **JUCE 8** + **`clap-juce-extensions`** | GPLv3 or Starter (<$20k/yr free) | Mature custom 2D UI, built-in `AudioFormatManager` / `UndoManager` / `juce::dsp::FFT`, plus `CLAP`, `VST3`, `AU`, and `Standalone` from one CMake target |
| **Spectral Time-Stretch** | **Signalsmith Stretch** | MIT (header-only) | Clean polyphonic quality, lush smear texture when pushed, real-time safe, zero link step |
| **Varispeed / Repitch** | Custom resampling (cubic / windowed sinc) | First-party | Tiny, near-zero CPU, classic tape/MPC pitch-follows-speed behavior |
| **Key Detection** | **`ChromaKeyDetector`** (`juce::dsp::FFT` Krumhansl-Schmuckler) | First-party / MIT | Zero extra dependencies (avoids `fftw3`/`vcpkg` on Windows) and no GPLv3 constraint; sits behind `KeyDetector` so `LibKeyFinder` remains swappable later |
| **Low-End Spectrogram** | `juce::dsp::FFT` | JUCE | Built-in, fast background/offline computation, zero extra dependencies |

### Alternatives Considered & Why They Were Not Chosen
- **Rust + `nih-plug` (`egui` / `vizia`):** Strong native CLAP and permissive licensing, *but* upstream `nih-plug` is in maintenance mode and integrating `Signalsmith Stretch` / `LibKeyFinder` would require C/C++ FFI bridges.
- **C++ + `iPlug2`:** Permissive zlib-like license and native CLAP, *but* smaller ecosystem and fewer built-in conveniences (e.g., `UndoManager`, audio decoders, UI primitives) for a timeline/spectrogram-heavy sampler.
- **Raw CLAP C API + custom UI:** Minimal dependencies, *but* requires rebuilding windowing, DPI scaling, audio file decoding, undo/redo, and text/input handling from scratch.
- **Rubber Band / SoundTouch (for Spectral):** Rubber Band is heavier with GPL/commercial licensing; SoundTouch introduces more metallic artifacts at extreme stretch ratios.
- **Essentia (for Key Detection):** Much heavier build/dependency footprint and AGPL license.

### Known Tradeoffs & Mitigations
- **Unofficial CLAP layer in JUCE 8:** Pin both `JUCE 8` and `clap-juce-extensions` versions (submodules / `FetchContent`) so minor JUCE updates cannot silently break builds. Re-evaluate switching to native CLAP when **JUCE 9** ships.
- **Licensing ceiling:** GPLv3 (open-source) or JUCE Starter (<$20k/yr) keeps the stack free. If a closed-source commercial release ever exceeds $20k/yr, JUCE requires Indie/Pro licensing and `LibKeyFinder` (GPLv3) should be swapped for a lightweight MIT/first-party Krumhansl-Schmuckler chromagram estimator.

## 8. Remaining Implementation Details (Next Phase)
- Exact static FFT window size / overlap / log-frequency resolution and default frequency bounds for the `Bass` / `Mid` / `Top` / `Full` Spectrum Inspector presets.
- Thresholds for the recall-biased Bass Guide overlay (sustain window length, peak sensitivity, octave/fundamental check).
- **Komplete Kontrol M32 MIDI Mode preset:** Default 8-knob CC mapping (`Knobs 1–4`: A/D/S/R, `Knob 5`: Global Pitch, `Knob 6`: Global Stretch, `Knob 7`: Chop Gain, `Knob 8`: Scroll/Select Chop) + incoming CC logging to `diagnostics.log` *(future: optional host parameter exposure for FL Studio "Link to controller" / automation).*
