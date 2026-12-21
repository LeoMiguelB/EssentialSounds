# Proposal

## Why
Producers frequently struggle to identify bass lines, chords, and top-line notes inside dense samples. Rather than relying on heavy neural stem separation, this feature replicates and streamlines the user's proven **FL Studio Wave Candy** workflow directly inside the plugin (**UC-10**, Penpot **Board 02**, reference: [wave-candy-spectrogram.png](../../../docs/reference/wave-candy-spectrogram.png)).

## What Changes
- Add a background static high-resolution FFT analyzer (`src/analysis/SpectrumAnalyzer.h/.cpp`) computing log-frequency spectrogram columns across the full audible spectrum so switching between `Bass`, `Mid`, `Top`, and `Full` requires **zero recomputation**.
- Add a **recall-biased Note Guide** tracker (Layer 1 per-frame peak tracking + Layer 2 light sustain/fundamental filtering, intentionally preferring extra candidates over hiding real notes).
- Add a toggleable **Spectrum Inspector** drawer (`src/ui/SpectrumInspectorView.h/.cpp`) rendering a **dense, continuous pixel-level FFT spectrogram heatmap** (purple/blue → red/orange → yellow/white energy ramp, granular horizontal harmonic traces, vertical transient stripes—*not* flat vector bars), with `Bass | Mid | Top | Full` presets, toggleable `Note Guide` overlay, and hover crosshair + `Note · Hz · cents` readout.
- Add a lightweight, click-free real-time **Reference Sine** oscillator (`src/audio/ReferenceSine.h/.cpp`) triggered while clicking and holding on any frequency band in the Spectrum Inspector.

## Capabilities

### New Capabilities
- `spectrum-inspector`: Toggleable Wave Candy-style high-res FFT spectrogram heatmap with switchable `Bass`/`Mid`/`Top`/`Full` ranges, recall-biased `Note Guide` overlay, hover pitch/frequency/cents readout, and click-hold reference sine audition.

### Modified Capabilities
- None.

## Impact
- **New files:** `src/analysis/SpectrumAnalyzer.h/.cpp`, `src/audio/ReferenceSine.h/.cpp`, `src/ui/SpectrumInspectorView.h/.cpp`.
- **Modified files:** `CMakeLists.txt`, `src/PluginProcessor.h/.cpp`, `src/PluginEditor.h/.cpp`, `src/ui/HeaderBar.h/.cpp` (activate `Spectrum` toggle).
- **Independent of:** Features 2, 3, and 4 (depends only on `SampleAsset.h` from Feature 1).
