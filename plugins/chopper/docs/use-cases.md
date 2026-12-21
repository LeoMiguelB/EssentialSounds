# Use Case Document

**Document Status:** Draft v1.0 (Aligned with approved User Workflow)  
**Primary Actor:** Music Producer (using a MIDI piano keyboard or computer/QWERTY keyboard inside a CLAP-compatible DAW)

---

## Summary of Core Use Cases

| ID | Use Case | Priority |
| :--- | :--- | :--- |
| UC-01 | Load Audio Sample Without Forced Sync | MVP |
| UC-02 | Configure Adaptive Keyboard View (MIDI / QWERTY) | MVP |
| UC-03 | Manually Align Beat / Warp Grid & Stretch for Tempo or Texture | MVP |
| UC-04 | Slice Audio via Play-and-Tap (Live Cueing) | MVP |
| UC-05 | Slice and Refine Audio in the Unified Timeline Editor | MVP |
| UC-06 | Generate Equal-Length Chops with Set Slicer | MVP |
| UC-07 | Map & Remap Chops to Keys (Chromatic + Manual) | MVP |
| UC-08 | Adjust Fundamental Per-Chop Playback & Envelope Controls | MVP |
| UC-09 | Perform in Chop Mode vs. Keyboard Mode | MVP |
| UC-10 | Inspect & Identify Bass, Mid & Top Notes with the Spectrum Inspector | MVP |
| UC-11 | Load, Map & Play a 16-Slot Drum Grid with Choke Groups | Next (Wireframe Approved) |

---

## UC-01: Load Audio Sample Without Forced Sync
- **Goal:** Quickly bring a sample into the plugin in its natural state without unwanted time-stretching or UI blocking.
- **Preconditions:** Plugin instance is open on a DAW track.
- **Main Flow:**
  1. Producer drags and drops (or opens via file picker) an audio file.
  2. Plugin renders a clean, monochrome waveform on the Unified Timeline.
  3. Audio keeps its **original tempo and pitch**—no automatic sync to host BPM occurs.
  4. Key detection (LibKeyFinder) runs asynchronously in the background and displays the estimated key once ready.
- **Acceptance Criteria:**
  - Loading never alters the audio's playback speed or pitch automatically.
  - Waveform is visible and playable before background key detection finishes.
  - Detected key is displayed as a lightweight non-blocking indicator.

---

## UC-02: Configure Adaptive Keyboard View (MIDI / QWERTY)
- **Goal:** Match the on-screen keyboard strip to the producer's actual physical input device.
- **Main Flow:**
  1. Producer selects input view mode: **MIDI Piano** or **QWERTY Keyboard**.
  2. In MIDI Piano mode, producer selects visible key count: `25`, `49`, `61`, or `88` keys (and base octave if smaller than 88).
  3. In QWERTY mode, UI switches to a dedicated typing-keyboard view mapped in a piano-row layout (`A-W-S-E-D...`).
- **Acceptance Criteria:**
  - On-screen view reflects the selected key count/layout immediately.
  - Incoming MIDI or typing-keyboard note events highlight the corresponding key in real time.

---

## UC-03: Manually Align Beat / Warp Grid & Stretch for Tempo or Texture
- **Goal:** Match sample timing to the project *or* intentionally warp audio as a creative texture—all on the producer's terms.
- **Main Flow:**
  1. Producer adjusts Beat / Warp Grid markers directly on the Unified Timeline (no separate Beat Grid window).
  2. Producer toggles/locks warp markers when they want to focus purely on chopping without accidental drags.
  3. Producer adjusts the **Global Time-Stretch** ratio manually.
  4. Producer selects the stretch algorithm:
     - **Varispeed / Repitch** (tape/vinyl character; pitch shifts with speed).
     - **Spectral / Phase Vocoder** (independent pitch/time; musical smear texture at extreme ratios).
- **Alternate Flow (Post-MVP / If Simple in MVP):**
  - Producer overrides the stretch ratio or algorithm on an individual chop.
- **Acceptance Criteria:**
  - Warp markers and chop markers coexist on one timeline without modal screen switching.
  - Switching algorithms audibly changes stretch character (repitch vs. smeared spectral).
  - No dedicated half-time/double-time buttons are required; ratios cover extreme stretching naturally.

---

## UC-04: Slice Audio via Play-and-Tap (Live Cueing)
- **Goal:** Create chops organically by ear while listening to the full track play back.
- **Main Flow:**
  1. Producer toggles `Arm / Live Slice` ON.
  2. Producer starts source track playback inside the plugin.
  3. At desired moments, producer taps any MIDI piano key or QWERTY key.
  4. A new chop marker is dropped at the current playhead position and bound immediately to the pressed key. By default (**Tap-to-Start**), each chop runs until the next chop's start marker (or end of track). *(Optional alternative: **Hold-to-Record**, where key-down sets Start and key-up sets End for isolated bursts/gaps.)*
  5. If the producer taps a key that already has a chop while armed, its cue point is overwritten with the new playhead position.
  6. Producer toggles `Arm / Live Slice` OFF; tapping keys now auditions/plays the existing chops.
- **Acceptance Criteria:**
  - Zero noticeable lag between key press and marker creation.
  - Visual marker appears immediately on the Unified Timeline during playback.
  - Disarming immediately returns keys to normal performance playback.

---

## UC-05: Slice and Refine Audio in the Unified Timeline Editor
- **Goal:** Precisely add, move, split, or remove chops with mouse/keyboard controls.
- **Main Flow:**
  1. Producer zooms and scrolls horizontally across the Unified Timeline.
  2. Producer double-clicks (or uses the Slice tool) to add a chop marker.
  3. Producer drags start/end handles of any chop to fine-tune boundaries.
  4. Producer splits an existing chop at the playhead or deletes unwanted chops.
  5. Producer uses Undo / Redo to step backward or forward through edits.
- **Acceptance Criteria:**
  - Chop edits are immediately reflected during playback without reloading audio.
  - Undo/redo reliably reverses marker creation, deletion, edge drags, and splits.
  - Optional warp-marker lock prevents accidentally dragging beat markers during editing.

---

## UC-06: Generate Equal-Length Chops with Set Slicer
- **Goal:** Rapidly partition a full track or selected region into evenly spaced consecutive slices.
- **Main Flow:**
  1. Producer selects either the whole track or highlights a specific region (e.g., 4 bars).
  2. Producer chooses a slice interval / division (e.g., 1/16 to 16 beats relative to the beat grid, or equal count).
  3. Plugin populates consecutive chop markers across the selected span and maps them chromatically to consecutive keys starting at the configured root note.
- **Acceptance Criteria:**
  - Works on both a full sample and a user-selected sub-region.
  - Replaces or creates slices cleanly and is undoable in one step.

---

## UC-07: Map & Remap Chops to Keys (Chromatic + Manual)
- **Goal:** Support natural chromatic sample flipping while allowing custom manual placement for drums or broken hardware keys.
- **Main Flow:**
  1. By default, newly generated chops map chromatically starting from a configurable root note (e.g., `C2` or `C3`).
  2. To remap manually, producer drags a chop onto a target key on the on-screen keyboard *or* clicks `Learn Key` and presses a physical MIDI/QWERTY key.
- **Acceptance Criteria:**
  - Any chop can be reassigned to any MIDI note without altering its start/end audio bounds.
  - Remapping over an occupied key clearly handles the swap/overwrite (and is undoable).

---

## UC-08: Adjust Fundamental Per-Chop Playback & Envelope Controls
- **Goal:** Shape each individual slice cleanly without cluttering the interface.
- **Main Flow:**
  1. Producer selects a chop (via clicking on the timeline or pressing its assigned key).
  2. Producer adjusts any fundamental parameter for that chop:
     - Start / End bounds
     - Gain / Level
     - ADSR envelope (4 rotary knobs: Attack, Decay, Sustain, Release)
     - Pitch (semitones)
     - Reverse toggle
     - Playback behavior: `Hold` vs. `Trigger`
     - Voicing: `Mono` (new chop cuts previous) vs. `Poly` (overlapping layers)
- **Acceptance Criteria:**
  - Changing a parameter affects only the selected chop.
  - ADSR release prevents clicks/pops when chopping abruptly.
  - Mono voicing cleanly cuts off the previously triggered chop.

---

## UC-09: Perform in Chop Mode vs. Keyboard Mode
- **Goal:** Flip between playing multiple slices and playing a single slice melodically across the keyboard.
- **Main Flow:**
  1. In **Chop Mode** (default), each assigned key triggers its own chop.
  2. Producer selects a chop and toggles **Keyboard Mode** ON (button or hotkey).
  3. The entire MIDI/QWERTY keyboard now plays the selected chop pitched chromatically across keys (respecting the active playback/envelope settings).
  4. Toggling **Keyboard Mode** OFF returns all keys to their mapped chops immediately.
- **Acceptance Criteria:**
  - Switching modes preserves all chop mappings and per-chop settings.
  - Both MIDI piano and QWERTY keyboards work identically in both modes.

---

## UC-10: Inspect & Identify Bass, Mid & Top Notes with the Spectrum Inspector
- **Goal:** Replicate and streamline the Wave Candy note-reading workflow directly inside the plugin—supporting bass lines, mid-range chords/melodies, and top notes without heavy neural stem separation.
- **Main Flow:**
  1. Producer opens the toggleable **Spectrum Inspector** drawer beneath the Unified Timeline.
  2. Plugin renders a **static high-resolution FFT spectrogram heatmap** (bright horizontal bands for sustained pitches, vertical stripes for transients) horizontally synced to the timeline/loop region.
  3. Producer switches the viewed frequency range preset as needed: **`Bass`** (low end), **`Mid`** (chords/melody fundamentals), **`Top`** (top-line notes/upper harmonics), or **`Full`**.
  4. Producer optionally enables the **Note Guide** overlay:
     - Highlights likely notes using spectral peak tracking + sustained-pitch filtering, **biased toward high recall** (preferring extra candidates over missing real notes).
     - The full intensity spectrogram remains visible underneath for visual forgiveness and trust—if an estimate is off, the raw horizontal band is still easy to read directly.
  5. Producer hovers the cursor over bright horizontal bands to read the exact **note name, octave, Hz, and cents offset** (e.g., `F1 • 43.7 Hz • +4¢`).
  6. *(Optional)* Producer clicks and holds on a frequency line to audition a quiet reference sine tone at that pitch to confirm by ear.
- **Acceptance Criteria:**
  - Spectrogram stays hidden when toggled off so it never crowds normal chopping.
  - Switching between `Bass`, `Mid`, `Top`, and `Full` updates the vertical frequency axis smoothly without recomputing from scratch.
  - Hover readout updates smoothly with accurate note/octave/Hz/cents mapping.
  - Note Guide overlay can be toggled independently so the raw Wave Candy-style heatmap is always inspectable.

---

## UC-11: Load, Map & Play a 16-Slot Drum Grid with Choke Groups
- **Goal:** Quickly build a playable drum kit inside a dedicated mode of the plugin without affecting the sample chopping workflow.
- **Preconditions:** Producer switches the header toggle from **`Sampler`** to **`Drums`** (one active mode per plugin instance; open a second instance in FL Studio to run sample chops and drums together).
- **Main Flow:**
  1. Plugin displays the fixed **4×4 (16-slot) drum grid** above the active **MIDI Piano** or **QWERTY** view.
  2. Producer drags and drops `WAV`, `FLAC`, `MP3`, or `AIFF` one-shot samples onto any empty pad slot (or onto a key).
  3. Producer selects a pad to inspect or tweak: `GAIN`, `PITCH`, rotary **ADSR** knobs (`A`, `D`, `S`, `R`), `Reverse`, `Hold | Trigger`, **Mute (`M`) / Solo (`S`)**, and **`Choke Group` (`None | A | B`)**.
  4. To remap a pad manually, producer clicks **`Learn Key`** and presses any MIDI or QWERTY key. Click **`Clear Slot`** to empty a pad.
  5. When playing pads assigned to the same choke group (e.g., `Closed HH` and `Open HH` both on **`A`**), triggering one immediately fades out the other playing pad in that group.
- **Acceptance Criteria:**
  - Switching between `Sampler` and `Drums` preserves session state cleanly (one active mode per instance).
  - Velocity toggle (`Vel: ON/OFF`) applies consistently to drum pad triggers.
  - Choke group `A` and `B` operate independently with click-free voice cutoffs; `None` pads never choke or get choked.
  - All 16 pad paths, key mappings, and per-pad parameters persist in DAW project save/reload.
