# Tasks

## 1. Pure Logic & Helpers *(Helium Low)*
- [x] 1.1 Implement `src/workflows/SetSlicer.h` and `src/workflows/SetSlicer.cpp` (`sliceEqual` for full sample or region, chromatic root mapping, deterministic bounds).
- [x] 1.2 Implement `src/workflows/LiveSliceController.h` and `src/workflows/LiveSliceController.cpp` (Tap-to-Start default + optional Hold-to-Record mode, clean overwrite/sort logic).

## 2. Unified Timeline UI *(Medium)*
- [x] 2.1 Implement `src/ui/TimelineView.h` and `src/ui/TimelineView.cpp`: cached monochrome min/max waveform, horizontal zoom/scroll, chop region highlights + note tags, edge-drag trim handles, playhead, double-click slice, split/delete callbacks, and clean ruler reservation for inline warp markers (Feature 4).

## 3. Source Transport & Wiring *(Medium)*
- [x] 3.1 Add lock-free source playback transport (`play`, `stop`, `loop`, `playheadSample`) to `PluginProcessor::processBlock` with zero heap allocations.
- [x] 3.2 Wire `TimelineView`, `SetSlicer` helper, `LiveSliceController` (`Arm / Live Slice`), and transport buttons into `PluginEditor` + register new files in `CMakeLists.txt`.
- [ ] 3.3 Verify build & manual checks (once Windows toolchain is installed): editor double-click/drag/undo, `Set Slicer` single-step undo, Play-and-Tap live cueing on MIDI & QWERTY, and `Learn Key` remap.
