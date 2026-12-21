# drum-grid Specification

## Purpose

TBD - created by archiving change drum-grid-and-mapping. Update Purpose after archive.

## Requirements

### Requirement: Single Active Plugin Mode (`Sampler | Drums`)
The plugin SHALL provide a top-level `Sampler | Drums` toggle in the header bar so only one mode is active at a time per plugin instance.

#### Scenario: Switching between Sampler and Drums
- **WHEN** the user toggles the header from `Sampler` to `Drums`
- **THEN** the workspace switches to the 4×4 drum grid and drum pad inspector
- **AND** MIDI/QWERTY note input triggers drum pads instead of sample chops
- **AND** switching back to `Sampler` preserves the loaded sample and all chops intact

### Requirement: Fixed 4×4 (16-Slot) Drum Grid
The Drums mode SHALL display a fixed 4×4 grid of 16 drum pad slots where users can load one-shot audio files (`WAV`, `FLAC`, `MP3`, `AIFF`) off the audio thread.

#### Scenario: Dropping a drum sample onto an empty pad
- **WHEN** the user drags and drops a valid audio file onto pad slot `N`
- **THEN** the file decodes asynchronously off the audio thread
- **AND** the pad displays its assigned key badge, display name, and filename once loaded

#### Scenario: Clearing a loaded pad
- **WHEN** the user selects a loaded pad and clicks `Clear Slot`
- **THEN** the pad's audio asset and metadata are cleared back to an empty drop slot without affecting other pads

### Requirement: Manual Key Mapping (`Learn Key`)
Each drum pad SHALL be manually mappable to any MIDI or QWERTY note via `Learn Key`, with the mapping reflected on the active bottom keyboard view.

#### Scenario: Remapping a pad to a new key
- **WHEN** the user selects a pad, clicks `Learn Key`, and presses a target key
- **THEN** the pad is assigned to that note and highlights on the MIDI Piano / QWERTY view
- **AND** if another pad previously occupied that note, the two pads swap notes cleanly

### Requirement: Per-Pad Controls and Mute / Solo
Each drum pad SHALL expose independent `GAIN`, `PITCH`, `ADSR` (4 rotary knobs), `Reverse`, `Hold | Trigger`, `Mute (M)`, and `Solo (S)` controls.

#### Scenario: Muting or soloing pads
- **WHEN** one or more pads have `Solo (S)` enabled
- **THEN** only soloed (and unmuted) pads produce audio when triggered
- **AND** a muted pad produces no audio when triggered

### Requirement: Choke Groups (`None | A | B`)
Each drum pad SHALL support a `Choke Group` setting of `None`, `A`, or `B`.

#### Scenario: Closed Hi-Hat choking Open Hi-Hat in Group A
- **GIVEN** `Open HH` and `Closed HH` are both assigned to `Choke Group A`
- **WHEN** `Open HH` is playing and `Closed HH` is triggered
- **THEN** the `Open HH` voice fades out immediately with a click-free fade while `Closed HH` plays

#### Scenario: Independent groups and None
- **GIVEN** a `Kick` is set to `None` and an `808` is set to `B`
- **WHEN** `Closed HH` (`A`) is triggered
- **THEN** neither `Kick` nor `808` is cut off

### Requirement: Drum Kit State Persistence
The plugin SHALL save and restore `appMode` and all 16 drum pads (file paths, key assignments, and per-pad parameters including choke group, mute, and solo) in DAW project state.

#### Scenario: Reloading a project with a saved drum kit
- **WHEN** a host saves and reloads a project containing a configured drum kit
- **THEN** the active mode, pad assignments, choke groups, and parameter values are restored
- **AND** missing sample files are handled safely without crashing
