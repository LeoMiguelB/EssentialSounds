# Spec: timeline-chopping

## Purpose
Enables producers to slice, refine, and remap samples through three complementary workflows—precision editor chopping, `Set Slicer`, and live Play-and-Tap cueing—all on one unified monochrome waveform timeline.

## ADDED Requirements

### Requirement: Precision Editor Chopping on Unified Timeline
The `TimelineView` SHALL render a monochrome waveform with horizontal zoom/scroll, chop region highlights, note tags, and playhead, supporting double-click to add a marker, dragging start/end edges to trim, splitting a chop at the playhead, deleting the selected chop, and full Undo/Redo.

#### Scenario: Double-clicking to drop a new chop marker
- **WHEN** the producer double-clicks on the monochrome waveform at a position inside an existing chop
- **THEN** a new chop marker is created at that sample position mapped to the next unused chromatic note (default starting at `C2`), and clicking `Undo` removes it cleanly

#### Scenario: Dragging a chop edge to trim
- **WHEN** the producer drags the start or end edge of a chop marker
- **THEN** the chop's sample boundary updates smoothly and is committed as a single undoable action on mouse release

### Requirement: Set Slicer Equal-Length Chop Generation
The plugin SHALL provide a `Set Slicer` action that partitions either the entire sample or a selected sub-region into equal-length consecutive chops mapped chromatically starting from the configured root note, recorded as a single undoable transaction.

#### Scenario: Slicing a sample into 8 equal chops
- **WHEN** the producer selects `Set Slicer` with `8` slices across the full sample
- **THEN** 8 consecutive equal-length chops are generated mapped chromatically (`C2`–`G2`) and a single `Undo` restores the prior chop list

### Requirement: Play-and-Tap (Arm / Live Slice) Live Cueing
While `Arm / Live Slice` is enabled and source track playback is active, pressing a MIDI or QWERTY key SHALL drop or overwrite a chop marker at the live playhead position with minimal latency. By default (**Tap-to-Start**), each chop runs until the next chop's start or end of track; optionally (**Hold-to-Record**), key-down sets Start and key-up sets End. Disarming immediately returns keys to normal chop auditioning.

#### Scenario: Dropping a slice live during playback
- **WHEN** `Arm / Live Slice` is ON, source playback is running, and the producer taps key `D2`
- **THEN** a chop marker bound to `D2` is dropped or overwritten at the current playhead position without stopping playback

#### Scenario: Returning to performance mode
- **WHEN** the producer toggles `Arm / Live Slice` OFF
- **THEN** tapping `D2` plays the `D2` chop instead of moving its marker

### Requirement: Manual Key Remapping
Producers SHALL be able to remap any selected chop to any MIDI note using `Learn Key` (or drag/drop), swapping note assignments cleanly if the target key is already occupied, with Undo/Redo support.

#### Scenario: Remapping a chop to avoid a broken key
- **WHEN** the producer enables `Learn Key` for chop `D2` and presses `E2`
- **THEN** the chop moves to `E2` (swapping if `E2` was occupied) without altering its audio Start/End bounds
