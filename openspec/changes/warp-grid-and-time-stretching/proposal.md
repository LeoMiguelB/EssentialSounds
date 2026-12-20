# Proposal

## Why
Producers want full manual control over sample tempo and creative stretch **texture**—never forced auto-sync on load, and never locked into a single "transparent" algorithm (**UC-03**, Penpot **Board 01**). Distinct engines (`Varispeed` tape/MPC repitch vs. `Signalsmith Stretch` lush spectral smear) plus inline Beat/Warp Grid markers directly on the unified timeline satisfy both timing and sound-design workflows.

## What Changes
- Introduce a pluggable **`TimeStretchEngine`** interface (`src/dsp/stretch/TimeStretchEngine.h`) with two MVP implementations:
  - **`VarispeedEngine`** (`src/dsp/stretch/VarispeedEngine.h/.cpp`): zero-artifact cubic/windowed-sinc resampling where pitch moves with speed.
  - **`SpectralStretchEngine`** (`src/dsp/stretch/SpectralStretchEngine.h/.cpp`): wraps pinned **`signalsmith-stretch` 1.4.0** (MIT header-only) for independent time/pitch stretching with musical smear texture at extreme ratios.
- Add inline **Beat/Warp Grid markers** (`WarpMarker`) and a **`Warp Lock`** toggle inside `TimelineView` so markers live on the same canvas as chops with no modal Beat Grid window.
- Wire global `STRETCH` ratio control + `Varispeed | Spectral` toggle in `Toolbar` into `SessionState` and `VoiceEngine`.

## Capabilities

### New Capabilities
- `warp-and-time-stretch`: Manual inline Beat/Warp Grid editing with lock toggle and pluggable global time-stretching (`Varispeed` and `Spectral` smear) with a clean per-chop override hook.

### Modified Capabilities
- None.

## Impact
- **New files:** `src/dsp/stretch/TimeStretchEngine.h`, `src/dsp/stretch/VarispeedEngine.h/.cpp`, `src/dsp/stretch/SpectralStretchEngine.h/.cpp`.
- **Modified files:** `CMakeLists.txt`, `src/audio/VoiceEngine.h/.cpp`, `src/ui/TimelineView.h/.cpp`, `src/ui/Toolbar.h/.cpp`, `src/PluginEditor.h/.cpp`.
- **Unlocks:** `session-persistence-and-daw-validation` (Feature 6).
