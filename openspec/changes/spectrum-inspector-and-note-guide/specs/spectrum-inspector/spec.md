# Spec: spectrum-inspector

## Purpose
Provides a toggleable FL Studio Wave Candy-style high-resolution FFT spectrogram heatmap synced to the loaded sample, allowing producers to read bass lines, mid-range chords/melodies, and top notes by eye and confirm pitches by ear.

## ADDED Requirements

### Requirement: Static High-Resolution FFT Heatmap
When a sample is loaded, the plugin SHALL compute a background-cached, static high-resolution FFT spectrogram mapped onto a log-frequency vertical axis and render it as a dense pixel-level intensity heatmap (quiet purple/blue → mid red/orange → bright yellow/white energy ramp, showing granular horizontal harmonic traces and vertical transient stripes). The main timeline waveform SHALL remain monochrome.

#### Scenario: Opening the Spectrum Inspector drawer
- **WHEN** the producer toggles `Spectrum` ON in the header bar while a sample is loaded
- **THEN** the Spectrum Inspector drawer opens below the timeline area displaying the Wave Candy-style intensity spectrogram heatmap without blocking audio playback

#### Scenario: Hiding the drawer when chopping
- **WHEN** the producer toggles `Spectrum` OFF
- **THEN** the drawer collapses cleanly so chopping controls have full vertical workspace

### Requirement: Instant Range Presets (Bass / Mid / Top / Full)
The Spectrum Inspector SHALL provide `Bass` (`20–250 Hz`), `Mid` (`150–1200 Hz`), `Top` (`800–6000 Hz`), and `Full` (`20–12000 Hz`) vertical range presets that slice the already-cached spectrogram data without recomputing the FFT.

#### Scenario: Switching from Bass to Mid range
- **WHEN** the producer clicks the `Mid` preset button
- **THEN** the Y-axis frequency labels and heatmap immediately zoom to `150–1200 Hz` without triggering a background FFT re-analysis

### Requirement: Recall-Biased Note Guide Overlay
The Spectrum Inspector SHALL offer an independently toggleable **Note Guide** overlay combining per-frame spectral peak tracking with light sustain/fundamental filtering, deliberately biased toward high recall (preferring extra candidate highlights over omitting real notes). The raw heatmap SHALL remain visible underneath for visual verification.

#### Scenario: Toggling Note Guide off to read raw heatmap
- **WHEN** the producer clicks `Note Guide` OFF
- **THEN** the highlight markers disappear while the full underlying spectrogram heatmap remains intact

### Requirement: Hover Pitch Readout & Click-Hold Reference Sine
Hovering anywhere on the spectrogram SHALL display a crosshair and readout showing the exact musical **note + octave, Hz, and cents offset** (e.g., `F1 · 43.7 Hz · +4¢`). Clicking and holding while `Ref Sine` is enabled SHALL play a quiet, click-free sine tone at the hovered frequency to verify the pitch by ear.

#### Scenario: Confirming a bass note by ear
- **WHEN** the producer hovers over a bright band at ~43.7 Hz with `Ref Sine` ON and holds the left mouse button
- **THEN** the readout shows `F1 · 43.7 Hz · +4¢` and a quiet smooth-ramped `43.7 Hz` sine tone plays until mouse release
