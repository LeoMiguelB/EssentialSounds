# Design

## Context
See [design-doc.md](../../../docs/design-doc.md) (Sections 4.1, 7), [use-cases.md](../../../docs/use-cases.md) (`UC-03`), and Penpot **Board 01**.

## Decisions
1. **`TimeStretchEngine` interface:**
   - Pure virtual interface with `prepare(double sampleRate, int maxChannels, int maxBlockSize)`, `reset()`, `setRatio(float stretchRatio)`, `setPitchSemitones(float semitones)`, and `process(const float* const* in, int numIn, float* const* out, int numOut)`.
   - Keeps future `WSOLA` (SoundTouch) and `Granular` engines drop-in ready without refactoring `VoiceEngine`.
2. **`VarispeedEngine`:**
   - Clean 4-point Hermite cubic interpolation resampling—tiny CPU, zero phase smear, classic vinyl/MPC pitch-follows-speed behavior.
3. **`SpectralStretchEngine`:**
   - Wraps `signalsmith::stretch::SignalsmithStretch<float>` (`presetDefault(channels, sampleRate)`), pre-allocated in `prepare()` so `process()` never allocates on the audio thread.
   - Maps `stretchRatio` (`0.25×`–`4.0×`) to input-vs-output consumption ratio and `pitchSemitones` via `setTransposeSemitones()`.
4. **Global first, per-chop override ready:**
   - Each voice resolves `const auto& st = chop.stretchOverride.value_or(snapshot.globalStretch)`.
   - `Toolbar` exposes an interactive `STRETCH` ratio control (drag/double-click reset to `1.00×`) and `Varispeed | Spectral` segmented toggle.
5. **Inline Warp Markers:**
   - Ruler flags (`1.1`, `1.2`, ..., `4.1`) are stored in `SessionState::warpMarkers` (seeded evenly on load if empty) and rendered/dragged right on `TimelineView`'s top ruler when `Warp Lock` is OFF.
