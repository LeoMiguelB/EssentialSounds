# Spec: warp-and-time-stretch

## Purpose
Gives producers manual control over Beat/Warp Grid alignment directly on the unified timeline and exposes distinct time-stretch algorithms (`Varispeed` and `Spectral`) for both tempo matching and creative texture.

## ADDED Requirements

### Requirement: Inline Beat / Warp Grid Markers with Lock Toggle
The unified timeline ruler SHALL display draggable Beat/Warp Grid markers alongside chop markers without requiring a separate Beat Grid modal view. Enabling `Warp Lock` SHALL prevent accidental dragging of warp markers while chopping.

#### Scenario: Dragging a warp marker when unlocked
- **WHEN** `Warp Lock` is OFF and the producer drags a bar/beat flag in the timeline ruler
- **THEN** the corresponding `WarpMarker` updates inline without leaving the main timeline view

#### Scenario: Protecting warp markers while chopping
- **WHEN** `Warp Lock` is ON and the producer clicks/drags near a ruler marker
- **THEN** the warp marker stays locked in place while chop editing remains active

### Requirement: Pluggable TimeStretchEngine (Varispeed & Spectral)
All time-stretching SHALL route through the `TimeStretchEngine` interface supporting at least `Varispeed` (pitch follows speed) and `Spectral` (**Signalsmith Stretch** independent pitch/time with smear texture at extreme ratios). Switching algorithms or adjusting the global stretch ratio SHALL take effect immediately with zero audio-thread allocations.

#### Scenario: Switching between Varispeed and Spectral smear
- **WHEN** the producer sets global stretch ratio to `0.50×` and toggles between `Varispeed` and `Spectral`
- **THEN** `Varispeed` plays half-speed down one octave with tape/vinyl character, while `Spectral` plays half-speed at the original pitch with smooth smeared spectral texture

### Requirement: Manual Stretch Control Only (No Auto-Sync / No 0.5x-2x Clutter)
The plugin SHALL apply stretching strictly when adjusted by the user—never auto-syncing on load, and without dedicated half-time/double-time buttons. The data model SHALL keep the optional `Chop.stretchOverride` slot ready to inherit global settings by default.

#### Scenario: Inheriting global stretch settings
- **WHEN** a chop has no `stretchOverride` set
- **THEN** playback uses the active global `StretchSettings` (ratio and algorithm)
