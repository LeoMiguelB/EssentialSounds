# Change: Standalone Drummer Plugin (`drum-grid-plugin`)

## Why
Separating the 16-slot Drum Grid out of **Chopper** into its own focused plugin (**Drummer**) keeps both instruments simple and single-purpose. Producers can load **Chopper** on one FL Studio mixer channel for sample slicing and **Drummer** on another for drum kits—with independent mixer routing, EQ, compression, and saved state.

## What Changes
- Create a new standalone plugin project at `plugins/drummer/` inside the **EssentialSounds** monorepo (`PRODUCT_NAME "Drummer"`, `CLAP_ID "com.essentialsounds.drummer"`, `PLUGIN_CODE Drm1`).
- Provide the fixed **4×4 (16-slot) drum grid**, drag-and-drop & native OS **`Load Pad`** sample loading (`WAV`, `FLAC`, `MP3`, `AIFF`), pad renaming (inline editor + double-click), drag-and-drop pad reordering (`swapDrumPads`), manual **`Learn Key`** mapping, **`Clear Slot`**, `Mute`/`Solo`, per-pad `GAIN`/`PITCH`/`ADSR`/`Reverse`/`Hold | Trigger`, **`Choke Group` (`None | A | B`)**, **`Vel: ON/OFF`**, adaptive **MIDI Piano (`25/49/61/88`) | QWERTY** views, and full XML session persistence.
- Remove the embedded Drums mode (`AppMode::Drums`, `DrumGridView`, `DrumPadInspectorStrip`, `Sampler | Drums` header switch) from `plugins/chopper/` so Chopper focuses strictly on sampling.
- Add `DrummerTests` CTest executable and update `SamplerTests` to match Chopper's focused scope.

## Non-Goals
- Built-in step sequencer (FL Studio's Piano Roll / Channel Rack handles sequencing).
- Multi-output DAW mixer routing per pad.
- Shared binary library refactor across plugins (deferred until a third plugin makes `common/` worthwhile).
