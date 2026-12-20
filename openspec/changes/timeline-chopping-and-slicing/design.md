# Design

## Context
See [design-doc.md](../../../docs/design-doc.md) (Sections 2, 3.2), [use-cases.md](../../../docs/use-cases.md) (`UC-04`, `UC-05`, `UC-06`, `UC-07`), and Penpot **Boards 01 & 03**.

## Decisions
1. **Waveform peak cache inside `TimelineView`:**
   - Precompute lightweight min/max peak pairs per pixel bucket whenever `SampleAsset` changes so `paint()` stays 60 fps regardless of sample length or zoom level.
   - Keep waveform rendering strictly **monochrome** (`#656D80` / `#B8C0D0`, no RGB frequency coloring).
2. **Source transport playback in `PluginProcessor`:**
   - Add a lightweight stereo source-track reader (lock-free atomics: `sourcePlaying`, `sourceLooping`, `sourcePlayheadSample`) so producers can listen to the raw sample continuously while tapping keys in `Arm / Live Slice` mode and see the playhead glide smoothly across both `TimelineView` and `SpectrumInspectorView`.
3. **`LiveSliceController` (Tap-to-Start default + optional Hold-to-Record):**
   - **Tap-to-Start:** On note-on while armed, finds or creates a chop mapped to `midiNote`, sets its `startSample = playhead`, and re-computes `endSample` of every sorted chop to point at the next chop's `startSample` (or `sampleLength`).
   - **Hold-to-Record (toggleable):** Note-on stores pending `{ midiNote, startSample }`; note-off commits `{ startSample, endSample = playhead }`.
4. **`SetSlicer`:**
   - Pure helper function `SetSlicer::sliceEqual(sampleLength, startSample, endSample, numSlices, rootMidiNote)` returning `std::vector<Chop>`—committed via `SessionState::replaceAllChops(..., "Set Slicer")` as one atomic undo transaction.
