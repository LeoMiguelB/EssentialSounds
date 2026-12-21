# Proposal

## Why
The plugin shell (`t01-cmake-juce-clap-scaffold`) opens cleanly, but producers cannot yet bring audio into the sampler or see its detected musical key. This feature delivers the first complete, testable producer workflow (**UC-01**, Penpot **Board 05**): loading any common audio file off the audio thread in its natural tempo/pitch (no forced auto-sync) while asynchronously surfacing the detected key.

## What Changes
- Introduce the shared `SampleAsset` model (`src/model/SampleAsset.h`) holding the decoded PCM buffer, sample rate, duration, file path/name, and optional detected key.
- Add asynchronous off-audio-thread sample decoding (`WAV`, `FLAC`, `MP3`, `AIFF`) via `juce::AudioFormatManager`, preserving the audio's original tempo and pitch with zero auto-sync or time-stretching on load.
- Add background musical key detection behind a thin `KeyDetector` interface using **`LibKeyFinder`**, with safe cancellation when a new file replaces an in-flight analysis.
- Implement the **Header Bar** (`src/ui/HeaderBar.*`) and **Empty / Load State** drop zone (`src/ui/EmptyStateView.*`) matching Penpot **Board 05** (`file` pill, `KEY` badge, `ORIG TEMPO · NO SYNC` indicator, drag-and-drop overlay, and `Browse Audio File...` button).
- Wire `SampleAsset` loading and non-blocking key badge updates through `SamplingPluginAudioProcessor` and `SamplingPluginAudioProcessorEditor`.

## Capabilities

### New Capabilities
- `sample-loading`: Allows producers to load audio files via drag-and-drop or file browser without blocking playback or altering original tempo/pitch, displays the loaded/empty state UI chrome, and detects the musical key asynchronously in the background.

### Modified Capabilities
- None.

## Impact
- **New files:** `src/model/SampleAsset.h`, `src/io/AudioFileLoader.h/.cpp`, `src/analysis/KeyDetector.h/.cpp`, `src/ui/HeaderBar.h/.cpp`, `src/ui/EmptyStateView.h/.cpp`.
- **Modified files:** `CMakeLists.txt` (add `LibKeyFinder` dependency + new source files), `src/PluginProcessor.h/.cpp`, `src/PluginEditor.h/.cpp`.
- **Unlocks:** `adaptive-keyboard-and-chop-playback` (Feature 2) and `spectrum-inspector-and-note-guide` (Feature 5).
