# Spec: sample-loading

## Purpose
Enables producers to bring audio files into the plugin quickly in their original state (no forced auto-sync), view clear empty/loaded status chrome, and receive non-blocking background key detection results.

## ADDED Requirements

### Requirement: Load Audio Without Forced Auto-Sync
The plugin SHALL decode supported audio files (`WAV`, `FLAC`, `MP3`, `AIFF`) off the audio thread via drag-and-drop or file browser selection, storing the decoded PCM buffer and metadata in a shared `SampleAsset` while strictly preserving original tempo, sample rate metadata, and pitch.

#### Scenario: Drag and drop a WAV file onto the empty state
- **WHEN** a producer drops a valid `.wav` file onto the plugin window
- **THEN** the file is decoded on a background thread without blocking audio or UI, the filename appears in the header file pill, the `ORIG TEMPO · NO SYNC` badge is shown, and no time-stretching or pitch-shifting is applied automatically

#### Scenario: Browse and load an unsupported or corrupt file
- **WHEN** a producer selects an unreadable or unsupported file
- **THEN** the plugin does not crash, preserves the previous state (empty or previously loaded sample), and surfaces a concise non-modal error message

### Requirement: Non-Blocking Background Key Detection
Immediately after a `SampleAsset` finishes decoding, the plugin SHALL run musical key detection asynchronously via the `KeyDetector` interface (`LibKeyFinder`) and publish the result to the header `KEY` badge once ready. Loading a new file while detection is running SHALL cancel or discard the stale result.

#### Scenario: Key badge updates after sample loads
- **WHEN** a sample finishes decoding and background key analysis completes
- **THEN** the header `KEY` badge transitions from analyzing state (e.g., `KEY: ...`) to the detected key label (e.g., `KEY: Fm`) without interrupting playback or UI interaction

#### Scenario: Rapidly replacing a sample during analysis
- **WHEN** a producer loads sample B before key detection finishes on sample A
- **THEN** sample A's analysis result is discarded and never overwrites sample B's key badge

### Requirement: Empty and Loaded Chrome State
When no sample is loaded, the plugin editor SHALL display the dark-studio Empty/Load State matching Penpot **Board 05** (drop target, format hint, `Browse Audio File...` button, and header chrome showing `No sample loaded`). Once a sample is loaded, the editor SHALL swap cleanly to the loaded workspace container.

#### Scenario: Initial plugin launch with no sample
- **WHEN** a user opens the plugin with no loaded sample
- **THEN** the `EmptyStateView` is visible with drag-and-drop target and file browser trigger, and the header reads `No sample loaded`
