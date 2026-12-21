## ADDED Requirements

### Requirement: Standalone Drummer Plugin Target
The repository SHALL build `Drummer` as an independent plugin project under `plugins/drummer/` (`CLAP`, `VST3`, `Standalone`) with unique plugin identity (`com.essentialsounds.drummer`, `Drm1`).

#### Scenario: Building Drummer alongside Chopper
- **WHEN** CMake configures and builds from the `EssentialSounds` root
- **THEN** both `Chopper.clap` and `Drummer.clap` build independently without source coupling

### Requirement: 16-Slot Drum Grid with Loading, Renaming & Reordering
Drummer SHALL provide a fixed 4×4 (16-slot) drum grid supporting drag-and-drop and native OS `Load Pad` file loading (`WAV`, `FLAC`, `MP3`, `AIFF`), pad renaming, and drag-and-drop pad reordering.

#### Scenario: Loading, renaming, and reordering pads
- **WHEN** a user loads a sample onto a slot, renames it, and drags it onto another slot
- **THEN** the sample decodes off the audio thread, displays the custom name, and swaps contents cleanly with the destination slot while keeping slot key assignments aligned

### Requirement: Choke Groups, Mute/Solo, Velocity Toggle & Key Mapping
Drummer SHALL support `Choke Group` (`None | A | B`) click-free voice cutoff, per-pad `Mute`/`Solo`, global `Vel: ON/OFF`, and manual `Learn Key` remapping on both MIDI Piano and QWERTY views.

#### Scenario: Choke group A cuts off another pad in group A
- **GIVEN** `Open HH` and `Closed HH` are in `Choke Group A`
- **WHEN** `Open HH` is playing and `Closed HH` is triggered
- **THEN** `Open HH` fades out cleanly while `Closed HH` plays without affecting `None` or `Group B` pads

### Requirement: Session Persistence
Drummer SHALL save and restore all 16 drum pads (paths, names, keys, parameters, choke groups, mute/solo), `velocitySensitive`, `inputViewConfig`, and `lastFolder` in XML plugin state.

#### Scenario: Reloading a saved Drummer session
- **WHEN** a host saves and reloads a Drummer instance
- **THEN** all pad metadata, mappings, choke groups, and settings restore cleanly even if sample files are missing
