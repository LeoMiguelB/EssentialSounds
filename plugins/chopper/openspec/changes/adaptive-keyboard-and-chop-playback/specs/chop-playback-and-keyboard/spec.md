# Spec: chop-playback-and-keyboard

## Purpose
Enables producers to trigger and shape chops using either an adaptive MIDI piano view or a dedicated QWERTY piano-row view, switch cleanly between `Chop Mode` and `Keyboard Mode`, and edit fundamental per-chop parameters with undo/redo.

## ADDED Requirements

### Requirement: Adaptive Input View (MIDI Piano & QWERTY)
The plugin SHALL allow switching between a configurable **MIDI Piano** view (`25`, `49`, `61`, or `88` visible keys with base octave offset) and a dedicated **QWERTY Keyboard** view (piano-row mapping `A–;` white keys, `W–P` black keys, `Z/X` octave shift), highlighting pressed keys in real time.

#### Scenario: Switching from MIDI Piano to QWERTY view
- **WHEN** the producer selects `QWERTY` in the header input switcher
- **THEN** the MIDI piano strip is replaced by the dedicated QWERTY keycap layout and the key-count selector (`25/49/61/88`) is hidden in favor of the piano-row indicator

#### Scenario: Adjusting visible MIDI key count
- **WHEN** the producer selects `25`, `49`, `61`, or `88` keys in MIDI Piano mode
- **THEN** the on-screen piano immediately updates its visible key range without altering existing chop note assignments

### Requirement: Real-Time Safe Chop Playback & Voicing
The audio engine SHALL trigger mapped chops from incoming MIDI or QWERTY note events in a lock-free, allocation-free `processBlock`, honoring each chop's Start/End bounds, Gain, Pitch (semitones), Reverse flag, 4-stage ADSR envelope, `Hold` vs. `Trigger` behavior, and `Mono` vs. `Poly` voicing.

#### Scenario: Mono voicing chokes previous chop
- **WHEN** chop A is playing in `Mono` mode and the producer triggers chop B
- **THEN** chop A smoothly stops with a click-free fade/release as chop B begins playing

#### Scenario: Hold vs. Trigger playback
- **WHEN** a chop is set to `Hold` and the key is released before the chop ends
- **THEN** the voice enters its ADSR Release stage immediately; when set to `Trigger`, the chop plays through to its End bound regardless of note-off timing

### Requirement: Chop Mode vs. Keyboard Mode
The plugin SHALL support toggling between **Chop Mode** (each key triggers its assigned chop) and **Keyboard Mode** (the entire keyboard plays the currently selected chop pitched chromatically relative to `C3 = 0 st`), preserving all chop mappings when switching back.

#### Scenario: Playing a selected chop chromatically
- **WHEN** the producer selects chop `D2`, enables `Keyboard Mode`, and presses `E3`
- **THEN** chop `D2` plays pitched up `+4` semitones using its active ADSR, Reverse, and voicing settings, and disabling `Keyboard Mode` restores individual chop mappings immediately

### Requirement: Per-Chop Inspector with Rotary ADSR Knobs & Undo/Redo
The plugin SHALL provide a per-chop parameter strip displaying Start/End bounds, Gain, Pitch, 4 rotary ADSR knobs (`A`, `D`, `S`, `R`), Reverse toggle, `Hold | Trigger`, `Mono | Poly`, a `Learn Key` hook, and a muted `Stretch Override: Inherit Global` slot. Every mutation SHALL affect only the selected chop and support Undo/Redo.

#### Scenario: Tweaking a rotary ADSR knob
- **WHEN** the producer turns the Release (`R`) knob on chop `D2` and then clicks `Undo`
- **THEN** only chop `D2`'s release time updates and clicking `Undo` reverts it cleanly to its previous value
