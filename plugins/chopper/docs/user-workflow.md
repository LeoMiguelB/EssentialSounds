# User Workflow Diagram

## Overview
This diagram captures the end-to-end producer workflow for the sampling plugin, from loading audio through manual tempo/texture shaping, chopping (live or precision editor), key mapping, performance playback, and low-frequency bass line inspection.

## Assumed Defaults
- **Play-and-Tap cueing:** Controlled by an `Arm / Live Slice` toggle (armed = drop/overwrite marker at playhead; disarmed = audition/play existing chop).
- **QWERTY keyboard layout:** Standard piano-row mapping (`A-W-S-E-D...`) shown in a dedicated typing-keyboard view.
- **Editor chopping:** Includes undo/redo alongside click-to-add, edge dragging, split at playhead, and delete.
- **Bass Guide overlay:** Biased toward **recall over strict filtering**—better to show an extra kick transient peak than accidentally hide a real bass note.

## Workflow Diagram

```mermaid
flowchart TD
    %% === 1. LOAD & SETUP ===
    subgraph LOAD["1. Load & Input Setup"]
        A["Load Audio Sample"] --> B["Render Monochrome Waveform on Unified Timeline"]
        A --> C["Run LibKeyFinder in Background (Show Detected Key)"]
        A --> D["Keep Original Tempo (No Auto-Sync on Load)"]
        E["Configure Input View"] --> E1["MIDI Piano View (25 / 49 / 61 / 88 Keys)"]
        E --> E2["Dedicated QWERTY Keyboard View (Piano-Row Layout)"]
    end

    B --> WORKSPACE["Unified Timeline Workspace"]
    C --> WORKSPACE
    D --> WORKSPACE
    E1 --> WORKSPACE
    E2 --> WORKSPACE

    %% === 2. TEMPO & TEXTURE ===
    subgraph TEMPO["2. Manual Tempo, Grid & Texture"]
        T1["Adjust Beat / Warp Markers Inline"] --> T2["Global Time-Stretch Control"]
        T2 --> T3["Select Stretch Algorithm"]
        T3 --> T3A["Varispeed / Repitch"]
        T3 --> T3B["Spectral / Phase Vocoder (Smear Texture)"]
    end

    WORKSPACE --> T1

    %% === 3. CHOPPING ===
    subgraph CHOP["3. Chopping Workflows (All on Unified Timeline)"]
        C1["Play-and-Tap (Live Cueing)"] --> C1A["Toggle Arm / Live Slice"]
        C1A -->|"Armed"| C1B["Play Track & Tap Key to Drop / Overwrite Marker"]
        C1A -->|"Disarmed"| C1C["Tap Key to Audition Existing Chop"]

        C2["Editor Chopping (Precision)"] --> C2A["Double-Click / Slice Tool to Drop Marker"]
        C2 --> C2B["Drag Marker Edges / Split / Delete / Undo-Redo"]

        C3["Set Slicer"] --> C3A["Select Whole Track or Highlighted Region"]
        C3A --> C3B["Generate Equal-Length Consecutive Chops"]
    end

    WORKSPACE --> C1
    WORKSPACE --> C2
    WORKSPACE --> C3
    T3A --> C1
    T3B --> C1

    %% === 4. MAPPING & PER-CHOP ===
    subgraph MAP["4. Mapping & Per-Chop Controls"]
        M1["Default Chromatic Key Mapping"] --> M2{"Custom Layout Needed?"}
        M2 -->|"Yes (e.g. Drums / Broken Key)"| M3["Manual Remap / Key Learn"]
        M2 -->|"No"| M4["Select Any Chop"]
        M3 --> M4
        M4 --> M5["Tweak Fundamentals: Start/End, Gain, ADSR, Pitch, Reverse"]
        M5 --> M6["Voicing: Hold vs Trigger, Mono vs Poly"]
        M6 --> M7["Optional: Per-Chop Stretch Override"]
    end

    C1B --> M1
    C2A --> M1
    C2B --> M1
    C3B --> M1

    %% === 5. PERFORMANCE ===
    subgraph PLAY["5. Play & Perform (MIDI or QWERTY)"]
        P1{"Playback Mode"}
        P1 -->|"Chop Mode"| P2["Each Key Triggers Its Assigned Chop"]
        P1 -->|"Keyboard Mode"| P3["Entire Keyboard Plays Selected Chop Chromatically"]
    end

    M6 --> P1
    M7 --> P1

    %% === 6. SPECTRUM INSPECTOR ===
    subgraph BASS["6. Wave Candy Spectrum Inspector (Toggleable Drawer)"]
        B1["Open Static High-Res Spectrogram Heatmap (Synced to Timeline)"]
        B1 --> B2["Choose Range Preset: Bass / Mid / Top / Full"]
        B2 --> B3["Toggle Note Guide Overlay (Peaks + Sustain, Recall-Biased)"]
        B3 --> B4["Hover Over Bright Bands -> Read Note / Hz / Cents"]
        B4 --> B5["Optional: Click to Hear Reference Sine Tone"]
        B5 --> B6["Replay / Write Bass, Chords, or Melody by Ear in DAW"]
    end

    WORKSPACE -.->|"Toggle Any Time"| B1
    P2 -.->|"Check Root / Notes"| B1

    %% === 7. DRUMS MODE (ONE MODE PER INSTANCE) ===
    subgraph DRUMS["7. Drums Mode (Separate Instance or Header Toggle)"]
        D1["Switch Header: Sampler | Drums"] --> D2["4x4 Fixed 16-Slot Drum Grid"]
        D2 --> D3["Drag & Drop WAV / FLAC / MP3 / AIFF One-Shots"]
        D3 --> D4["Manual Key Map (Learn Key) on MIDI or QWERTY"]
        D4 --> D5["Per-Pad Gain / Pitch / ADSR / Reverse / Hold-Trigger / M-S"]
        D5 --> D6["Optional Choke Group: None | A | B (e.g. Closed HH cuts Open HH)"]
    end
```

## Key Phase Highlights
1. **Load & Input Setup:** No forced auto-sync. Waveform is immediately usable while key detection runs quietly in the background. Input view adapts to the user's MIDI keyboard size or switches to a dedicated QWERTY layout.
2. **Manual Tempo, Grid & Texture:** Beat/warp markers stay inline on the same canvas as chops. Stretching is intentionally user-driven and doubles as a creative texture tool (starting with Varispeed and Spectral).
3. **Chopping Workflows:** Live Play-and-Tap, precision editor slicing, and equal-length `Set Slicer` all operate on the same unified timeline and chop list.
4. **Mapping & Per-Chop Controls:** Chromatic mapping is the default for samples; manual remapping / Key Learn handles drums or hardware quirks. Fundamental per-chop parameters live here without crowding the MVP with filters, FX, or multi-output routing.
5. **Play & Perform:** Switch cleanly between `Chop Mode` (one key per chop) and `Keyboard Mode` (one chop pitched across the keyboard).
6. **Spectrum Inspector:** Toggleable Wave Candy-style high-res intensity spectrogram aligned to the timeline with `Bass` / `Mid` / `Top` / `Full` range presets, a recall-biased Note Guide overlay, and hover readout for reading bass lines, chords, or melodies by ear.
