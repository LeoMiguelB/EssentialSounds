# Spec: session-persistence

## Purpose
Ensures complete producer sessions persist accurately across DAW project saves/reloads and behave safely on the real-time audio thread.

## ADDED Requirements

### Requirement: Full Session State Save and Restore
The plugin SHALL serialize and restore the loaded sample file path, chop list (bounds, note map, gain, ADSR, pitch, reverse, Hold/Trigger, Mono/Poly), inline warp markers, global stretch settings, playback mode, and adaptive input view configuration via `getStateInformation` / `setStateInformation`.

#### Scenario: Reloading a DAW project restores the full session
- **WHEN** a producer saves a DAW project with a loaded sample and custom chops and later reopens the project
- **THEN** the sample reloads asynchronously while all chops, key mappings, ADSR knob values, warp markers, stretch settings, and MIDI/QWERTY view config are restored accurately

#### Scenario: Missing audio file on reload
- **WHEN** a saved sample file has been moved or deleted before reopening the project
- **THEN** the plugin loads safely without crashing and displays a concise non-modal error message while preserving the saved chop metadata
