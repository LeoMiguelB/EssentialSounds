# Tasks

## 1. FFT Backend & Reference Sine *(Parallel)*
- [x] 1.1 *(Medium)* Implement `src/analysis/SpectrumAnalyzer.h` and `src/analysis/SpectrumAnalyzer.cpp`: static high-res `juce::dsp::FFT` (order 13, Hann window), log-frequency row cache (`20 Hz – 12 kHz`), Hz↔note/cents helpers, `loadGeneration` cancellation, and recall-biased Layer 1+2 `Note Guide` peak/sustain extraction.
- [x] 1.2 *(Helium Low)* Implement `src/audio/ReferenceSine.h` and `src/audio/ReferenceSine.cpp`: lock-free real-time safe sine oscillator with smooth `10 ms` fade-in/out envelope.

## 2. Heatmap Drawer UI *(Medium)*
- [x] 2.1 Implement `src/ui/SpectrumInspectorView.h` and `src/ui/SpectrumInspectorView.cpp`: `juce::Image` pixel-raster thermal heatmap matching [wave-candy-spectrogram.png](../../../docs/reference/wave-candy-spectrogram.png), `Bass | Mid | Top | Full` presets (zero recompute), toggleable `Note Guide` overlay, `Ref Sine` toggle, log-frequency Y-axis ticks, hover crosshair + `Note · Hz · cents` readout, and mouse-down/up callbacks for `ReferenceSine`.

## 3. Wiring & Verification *(Medium)*
- [x] 3.1 Activate the `Spectrum` toggle button in `HeaderBar` and wire `SpectrumAnalyzer`, `SpectrumInspectorView`, and `ReferenceSine` into `PluginProcessor` / `PluginEditor` (and register files in `CMakeLists.txt`).
- [ ] 3.2 Verify build & manual test (once Windows toolchain is installed): load a bass-heavy loop, confirm dense Wave Candy-style heatmap, switch `Bass/Mid/Top/Full` instantaneously, toggle `Note Guide`, verify hover pitch accuracy, and audition notes with `Ref Sine`.
