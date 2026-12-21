# Design

## Context
See [design-doc.md](../../../docs/design-doc.md) (Sections 3.2, 4.2, 7) and [use-cases.md](../../../docs/use-cases.md) (`UC-01`). Reference layout: Penpot **Board 05** (`05 - Empty / Load State`).

## Decisions
1. **Immutable `SampleAsset` handoff (`std::shared_ptr<const SampleAsset>`):**
   - Decoding creates a fresh `SampleAsset` containing `juce::AudioBuffer<float>`, `double sourceSampleRate`, `juce::File file`, and `juce::String displayName`.
   - Once published, audio buffer data is immutable, so the UI, audio engine, and background analyzers can safely hold read-only references with zero locks on the audio thread.
   - Detected key is stored separately in an atomic generation-tagged state field so updating the key badge never requires copying the PCM buffer.
2. **Generation-counter cancellation for `KeyDetector`:**
   - Each load increments `uint64_t loadGeneration`.
   - Background `KeyDetector` (`LibKeyFinder`) runs off the message and audio threads on a monophonic downmix of the loaded buffer. Before publishing the key to the message thread (`juce::MessageManager::callAsync`), it checks that `generation == currentGeneration` so stale results are always dropped cleanly.
   - Wrapping `LibKeyFinder` behind a tiny `KeyDetector` interface keeps a future swap to an MIT chromagram estimator trivial if commercial closed-source licensing is ever needed.
3. **File decoding (`AudioFileLoader`):**
   - Uses `juce::AudioFormatManager::registerBasicFormats()` (WAV/AIFF/FLAC/MP3 on JUCE 8 Windows).
   - Runs decoding on a background worker thread and delivers either `SampleAsset` or a human-readable error message back on the message thread.
4. **UI Chrome (`HeaderBar` + `EmptyStateView`):**
   - Match Penpot **Board 05** colors (`#16181D`, `#1E2128`, `#323744`, `#5EC2E6` accent, `#9AA3B5` muted text).
   - `HeaderBar` holds the app mark, file pill, `KEY` badge (`KEY: --` / `KEY: ...` / `KEY: Fm`), `ORIG TEMPO · NO SYNC` pill, and placeholder slots for `Undo/Redo`, `MIDI Piano | QWERTY`, `25/49/61/88`, and `Spectrum` toggle so Feature 2 & Feature 5 plug straight in.

## Risks / Notes
- **`LibKeyFinder` build dependency:** Check whether `LibKeyFinder` builds cleanly via CMake `FetchContent` on Windows MSVC (may require `fftw3` or a minimal CMake shim). If `LibKeyFinder` pulls heavy Windows dependencies, flag immediately before complicating `CMakeLists.txt`.
- **MP3 decoding on Windows:** Confirm `juce::AudioFormatManager::registerBasicFormats()` includes `MP3AudioFormat` on JUCE 8; note if `JUCE_USE_MP3AUDIOFORMAT=1` is needed.
