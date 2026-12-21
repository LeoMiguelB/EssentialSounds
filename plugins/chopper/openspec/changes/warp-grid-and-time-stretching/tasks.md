# Tasks

## 1. Pluggable TimeStretchEngine *(Parallel)*
- [x] 1.1 *(Medium)* Define `src/dsp/stretch/TimeStretchEngine.h` interface (`prepare`, `reset`, `setRatio`, `setPitchSemitones`, `process`).
- [x] 1.2 *(Helium Low)* Implement `src/dsp/stretch/VarispeedEngine.h` and `src/dsp/stretch/VarispeedEngine.cpp` (4-point cubic Hermite resampling, zero allocations).
- [x] 1.3 *(Medium)* Implement `src/dsp/stretch/SpectralStretchEngine.h` and `src/dsp/stretch/SpectralStretchEngine.cpp` wrapping `signalsmith-stretch.h` (`presetDefault`, pre-allocated buffers, `setTransposeSemitones`).

## 2. Voice Engine & Inline Warp Markers *(Medium)*
- [x] 2.1 Prepare `TimeStretchEngine` (`Varispeed` + `Spectral`) instances in `PluginProcessor` and wire global stretch settings + `Chop.stretchOverride` hook.
- [x] 2.2 Add draggable inline `WarpMarker` flags and `Warp Lock` guard to `TimelineView`'s top ruler (synced with `SessionState`).
- [x] 2.3 Register all new files in `CMakeLists.txt` (interactive `STRETCH` drag + full voice-engine stretch hookup refined during Windows build pass).

## 3. Verification *(Medium)*
- [ ] 3.1 Verify build & manual checks (once Windows toolchain is installed): compare `0.50×` `Varispeed` vs `Spectral` smear texture, verify `Warp Lock` blocks ruler marker drags, confirm no forced auto-sync on load.
