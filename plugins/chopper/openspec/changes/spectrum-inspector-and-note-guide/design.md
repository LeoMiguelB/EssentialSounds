# Design

## Context
See [design-doc.md](../../../docs/design-doc.md) (Section 4.3), [use-cases.md](../../../docs/use-cases.md) (`UC-10`), Penpot **Board 02**, and visual reference [wave-candy-spectrogram.png](../../../docs/reference/wave-candy-spectrogram.png).

## Decisions
1. **Static High-Res FFT Cache (`SpectrumAnalyzer`):**
   - Run offline/background analysis using `juce::dsp::FFT` (order `13` = `8192` samples, Hann window, ~`75%` overlap or capped column count for long files) to get sharp low-end frequency resolution (~`5.4 Hz/bin` at `44.1 kHz`—distinguishes `E1` vs `F1` clearly!).
   - Store a compact 2D magnitude table (`[column][logFreqRow]`, e.g. `512` log-spaced rows covering `20 Hz – 12 kHz`) normalized in dB (`-84 dB` to `0 dB`).
   - Switching `Bass` / `Mid` / `Top` / `Full` simply remaps which row slice `[rowMin, rowMax]` of the cached `juce::Image` / table is drawn—zero recomputation!
   - Guard background analysis with the same `loadGeneration` + `weakAlive` cancellation pattern used in `AudioFileLoader` and `ChromaKeyDetector`.
2. **Pixel-Level Heatmap Raster (`SpectrumInspectorView`):**
   - Render into a `juce::Image (ARGB)` using a Wave Candy-inspired thermal color LUT:
     - `-84 dB` → deep dark background `#120F1F`
     - `-60 dB` → muted violet/blue `#3B2A75`
     - `-36 dB` → warm crimson/red `#C92F2B`
     - `-18 dB` → bright orange `#FF7D2E`
     - `0 dB` → hot yellow-white `#FFF2A8`
   - Do **not** draw flat vector bars (see Penpot **Board 02** agent note).
3. **Recall-Biased Note Guide (Layer 1 + Layer 2):**
   - In each time column, find strongest local peaks inside the active preset band.
   - Apply a **gentle** sustain requirement (~2–3 consecutive columns within `±0.5` semitone) so ultra-short broadband noise is toned down while real bass notes (and occasional kicks) stay highlighted.
   - Draw crisp, thin mint (`#6EE7B7`) marker dots/segments slightly offset below/over the bright harmonic bands so the raw heatmap always shines through.
4. **Click-Free `ReferenceSine`:**
   - Lock-free atomics: `std::atomic<bool> active`, `std::atomic<float> targetFreqHz`, `std::atomic<float> targetGain` (default quiet, e.g., `-16 dB`).
   - Audio thread maintains phase and `10 ms` linear/one-pole gain ramp so pressing/releasing on the spectrogram produces zero clicks.
