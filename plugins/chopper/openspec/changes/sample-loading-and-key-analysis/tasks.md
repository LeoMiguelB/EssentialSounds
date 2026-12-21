# Tasks

## 1. Shared Asset Model *(Medium)*
- [x] 1.1 Create `src/model/SampleAsset.h` defining immutable `SampleAsset` (`buffer`, `sourceSampleRate`, `file`, `displayName`, `numSamples()`, `durationSeconds()`).

## 2. Parallel Backend & UI Tasks *(Helium Low)*
- [x] 2.1 Implement `src/io/AudioFileLoader.h` and `src/io/AudioFileLoader.cpp` using `juce::AudioFormatManager` on a background thread (preserving original tempo/pitch, returning `std::shared_ptr<const SampleAsset>` or error string).
- [x] 2.2 Implement `src/ui/HeaderBar.h` and `src/ui/HeaderBar.cpp` matching Penpot **Board 05** (app mark, file pill, `KEY` badge with idle/analyzing/detected states, `ORIG TEMPO · NO SYNC` badge, and clean placeholder slots for upcoming controls).
- [x] 2.3 Implement `src/ui/EmptyStateView.h` and `src/ui/EmptyStateView.cpp` matching Penpot **Board 05** (drag-and-drop visual highlight, format hint, `Browse Audio File...` trigger using `juce::FileChooser`, concise error readout).

## 3. Async Key Detection *(Medium)*
- [x] 3.1 Define `src/analysis/KeyDetector.h` interface and implement zero-dependency `juce::dsp::FFT` Krumhansl-Schmuckler `ChromaKeyDetector` in `src/analysis/KeyDetector.cpp` with `loadGeneration` stale-result cancellation (`LibKeyFinder` dropped for MVP to avoid `fftw3`/`vcpkg` on Windows; swappable later via `KeyDetector`).
- [x] 3.2 Update `CMakeLists.txt` to add `src/` include path, enable `JUCE_USE_MP3AUDIOFORMAT=1`, and register all new source files (no external `fftw3` dependency needed).

## 4. Wiring & Verification *(Medium)*
- [x] 4.1 Wire `AudioFileLoader` and `KeyDetector` into `PluginProcessor` (keeping `processBlock` lock-free and allocation-free) and swap `EmptyStateView` ↔ loaded placeholder in `PluginEditor`.
- [x] 4.2 Enable drag-and-drop (`juce::FileDragAndDropTarget`) across `PluginEditor`.
- [ ] 4.3 Verify build + manual test (when Windows toolchain is installed): drag/drop WAV, confirm `ORIG TEMPO · NO SYNC`, confirm `KEY` badge updates asynchronously, and confirm corrupt file fails gracefully.
