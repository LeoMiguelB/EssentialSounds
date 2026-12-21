# Proposal

## Why
Producers need fast, tactile ways to carve full tracks into playable chops directly inside one unified workspace—without bouncing between external audio editors or relying on black-box hit detection (**UC-04**, **UC-05**, **UC-06**, **UC-07**, Penpot **Boards 01 & 03**).

## What Changes
- Replace the placeholder waveform box in `PluginEditor` with **`TimelineView`** (`src/ui/TimelineView.h/.cpp`): monochrome waveform with zoom/scroll, chop region highlights, note tags, edge-drag trim handles, playhead, double-click/slice-tool marker creation, split at playhead, delete, and undo/redo.
- Add **`SetSlicer`** (`src/workflows/SetSlicer.h/.cpp`) generating consecutive equal-length chops across either the whole sample or a selected region using beat/count divisions as **one atomic undoable transaction**.
- Add **`LiveSliceController`** (`src/workflows/LiveSliceController.h/.cpp`) + source transport playback in `PluginProcessor` powering **`Arm / Live Slice` Play-and-Tap**: default **Tap-to-Start** (each chop runs to the next chop's start or end of track) plus optional **Hold-to-Record** (key-down = Start, key-up = End).
- Wire **manual remap / `Learn Key`** between `ChopInspectorStrip`, `MidiPianoView`, and `SessionState::remapChopToNote`.

## Capabilities

### New Capabilities
- `timeline-chopping`: Precision editor slicing, equal-length `Set Slicer`, real-time `Arm / Live Slice` cueing, and manual key remapping on a single unified monochrome waveform timeline.

### Modified Capabilities
- None.

## Impact
- **New files:** `src/ui/TimelineView.h/.cpp`, `src/workflows/SetSlicer.h/.cpp`, `src/workflows/LiveSliceController.h/.cpp`.
- **Modified files:** `CMakeLists.txt`, `src/PluginProcessor.h/.cpp`, `src/PluginEditor.h/.cpp`, `src/ui/Toolbar.h/.cpp`.
- **Unlocks:** `session-persistence-and-daw-validation` (Feature 6).
