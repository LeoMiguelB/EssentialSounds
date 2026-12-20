# OpenSpec Feature Roadmap

**Principle:** Each OpenSpec change represents **one complete, user-facing feature (behavioral capability)**—not a small horizontal plumbing layer. Parallelism happens *inside* each change's `tasks.md` (assigning independent backend/UI/test tasks to **Helium (Low)** workers while **Medium/High** handles specs, RT-safe audio/DSP, and diff review) and *across* independent features.

**Companion Docs:** [design-doc.md](./design-doc.md) · [use-cases.md](./use-cases.md) · [user-workflow.md](./user-workflow.md) · [wave-candy-spectrogram.png](./reference/wave-candy-spectrogram.png)

---

## Feature Dependency Graph

```mermaid
flowchart LR
    F0["t01-cmake-juce-clap-scaffold (Done - Build Pending)"]
    F1["1. sample-loading-and-key-analysis"]
    F2["2. adaptive-keyboard-and-chop-playback"]
    F3["3. timeline-chopping-and-slicing"]
    F4["4. warp-grid-and-time-stretching"]
    F5["5. spectrum-inspector-and-note-guide"]
    F6["6. session-persistence-and-daw-validation"]

    F0 --> F1
    F1 --> F2
    F2 --> F3
    F2 --> F4
    F1 --> F5
    F3 --> F6
    F4 --> F6
    F5 --> F6
    F2 --> F7
    F7 --> F6
```

---

## Feature Specs Summary

| # | OpenSpec Change Name | User-Facing Feature & Behavior | Use Cases / Wireframes | Thinking Split |
| :--- | :--- | :--- | :--- | :--- |
| **0** | `t01-cmake-juce-clap-scaffold` | C++20 CMake build system, pinned `JUCE 8` + `clap-juce-extensions` + `Signalsmith Stretch`, `CLAP` / `VST3` / `Standalone` shell *(code written; Windows build pending toolchain)* | Foundation | Low (done) + Medium review |
| **1** | **`sample-loading-and-key-analysis`** | Drag/drop or browse audio files (WAV/FLAC/MP3/AIFF) off the audio thread, preserve original tempo/pitch (no auto-sync on load), display empty/loaded app chrome, and run async `LibKeyFinder` key detection with a non-blocking `KEY` badge | UC-01 · Board 05 + Header | **Low** for loader/UI chrome · **Medium** for async thread safety / `LibKeyFinder` integration |
| **2** | **`adaptive-keyboard-and-chop-playback`** | Core session model (`SampleAsset`, `Chop`, `WarpMarker`, `StretchSettings`, `UndoManager`, lock-free audio handoff), RT-safe Voice Engine, adaptive MIDI (`25/49/61/88`) & QWERTY (`A–;`, `W–P`, `Z/X`) views, Per-Chop Inspector Strip (4 rotary ADSR knobs, Gain, Pitch, Reverse, Hold/Trigger, Mono/Poly), and `Chop Mode` vs `Keyboard Mode` | UC-02, UC-08, UC-09 · Boards 01, 03, 04 | **Medium** for data contract + Voice Engine · **Low** for MIDI/QWERTY views + Per-Chop Strip |
| **3** | **`timeline-chopping-and-slicing`** | Unified monochrome waveform timeline with editor chopping (double-click, drag edges, split at playhead, delete, undo/redo), `Set Slicer` (equal-length chops across track/region, atomic undo), `Arm / Live Slice` Play-and-Tap (Tap-to-Start default + optional Hold-to-Record), and manual remap / `Learn Key` | UC-04, UC-05, UC-06, UC-07 · Boards 01 & 03 | **Low** for `Set Slicer` + UI controls · **Medium** for drag/zoom edge cases + Live Slice state machine |
| **4** | **`warp-grid-and-time-stretching`** | Inline draggable Beat/Warp Grid markers (`Warp Lock` toggle) on the unified timeline + manual global time-stretch ratio + pluggable `TimeStretchEngine` (`Varispeed` + `Signalsmith Stretch` spectral smear) + optional per-chop override hook | UC-03 · Board 01 | **Medium** for `TimeStretchEngine` buffering/latency · **Low** for UI toggles & marker lock |
| **5** | **`spectrum-inspector-and-note-guide`** | Toggleable Wave Candy-style pixel-raster FFT spectrogram heatmap drawer (reference: `wave-candy-spectrogram.png`), static high-res FFT bands, `Bass \| Mid \| Top \| Full` presets (zero recompute), recall-biased `Note Guide` overlay, hover `Note · Hz · cents` readout, and click-hold reference sine oscillator | UC-10 · Board 02 | **Medium** for FFT/log-freq math & recall-biased guide · **Low** for Reference Sine + preset bar UI |
| **6** | **`session-persistence-and-daw-validation`** | Save & restore full plugin state in CLAP/VST3 DAW projects, real-time safety audit (no allocs/locks on audio thread), and end-to-end smoke test in Standalone + FL Studio 2024+ | All UCs (`UC-01`–`UC-11`) | **Medium** |
| **7** | **`drum-grid-and-mapping`** | Top-level `Sampler \| Drums` mode switch (one active mode per instance), fixed 4×4 (16-slot) drum grid, drag-drop one-shot loading, manual `Learn Key` / `Clear Slot`, per-pad Gain/Pitch/ADSR/Reverse/Hold-or-Trigger/Mute/Solo, and **`Choke Group` (`None \| A \| B`)** | UC-11 · Board 06 | **Medium** for voice choking & state model · **Low** for 4×4 pad grid & inspector UI |

---

## Execution Rhythm (Human-in-the-Loop)
1. **Propose:** Run `openspec propose` for one feature change (`proposal.md`, `specs/`, `design.md`, `tasks.md`).
2. **Review:** User approves the behavioral spec before code is written.
3. **Execute:** Fan out parallel **Helium (Low)** workers on well-scoped tasks; keep RT-safe audio/DSP & architecture on **Medium/High**.
4. **Verify & Review:** Update the integration/system test suite (`tests/SamplerTests.cpp`) for every new or changed feature, rebuild both **Release `Sampler.clap`** (symlink target) and **Debug `Sampler.exe`**, run `ctest`, check off tasks, then move to the next feature.
