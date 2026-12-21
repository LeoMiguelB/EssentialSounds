# Chopper — User Manual

Welcome! **Chopper** is a straightforward, keyboard-first sampling instrument built for chopping full audio tracks, flipping them with either a **MIDI piano** or your **computer (QWERTY) keyboard**, stretching audio for tempo or creative texture, and reading bass lines, chords, and melodies directly inside the plugin.

Everything follows one simple rule: **you stay in control.** Loading a sample never secretly warps or stretches it to your DAW tempo, and every destructive edit is undoable.

---

## 1. Getting Started (Standalone or FL Studio)

### Using Standalone (`Chopper.exe`)
- Double-click **`Chopper.exe`** (under `build\SamplingPlugin_artefacts\Release\Standalone\` or `Debug\Standalone\`).
- No DAW required—it uses your computer's audio output and MIDI keyboard directly.

### Using in FL Studio 2024+ (CLAP)
1. Make sure `Chopper.clap` is in your CLAP folder (`C:\Program Files\Common Files\CLAP\` or `%LOCALAPPDATA%\Programs\Common\CLAP\`).
2. In FL Studio, open **Options → Manage plugins → Find installed plugins**.
3. Load **Chopper** onto a channel.

> **Tip (FL Studio Keyboard Focus):** If keyboard shortcuts like `Space` control FL Studio instead of the plugin, click inside the **Sampler** window and make sure the small **keyboard focus icon** in FL Studio's plugin wrapper title bar is enabled.

---

## 2. The Workspace at a Glance

1. **Header Bar (Top):**
   - **File pill** — Shows the loaded sample name (or `No sample loaded`).
   - **`KEY` badge** — Displays the automatically detected musical key once background analysis finishes (e.g., `KEY: C#`, `KEY: Fm`).
   - **`ORIG TEMPO · NO SYNC`** — Confirms the sample is playing at its natural tempo and pitch.
   - **`Undo` / `Redo`** — Steps backward/forward through chop edits.
   - **`MIDI Piano | QWERTY`** — Switches the bottom keyboard view to match what you're playing on.
   - **`25 | 49 | 61 | 88`** — Sets how many keys are shown in **MIDI Piano** view.
   - **`Spectrum`** — Opens or closes the Wave Candy-style frequency heatmap drawer.
   - **`Sampler | Drums`** *(planned wireframe — Board 06)* — Switches the active mode between sample chopping and the **16-slot Drum Grid**. *(One mode is active at a time; open a second plugin instance in FL Studio if you want both sample chops and drums together.)*

2. **Toolbar (Second Row):**
   - **`Chop Mode | Keyboard Mode`** — Choose between playing *many chops* (one per key) or *one chop pitched across the whole keyboard*.
   - **`Arm / Live Slice`** — Lets you drop chops on the fly while listening to the track play.
   - **`Set Slicer`** — Instantly slices the sample into `4`, `8`, `16`, or `32` equal chops.
   - **`Warp Lock`** — Locks the top Beat/Warp Grid flags so you don't accidentally drag them while chopping.
   - **`PITCH`** — Shifts all chops globally (`-24` to `+24 st`; double-click resets to `0 st`).
   - **`STRETCH` + `Varispeed | Spectral`** — Choose how pitching and stretching sound.
   - **`Play` / `Stop` / `Loop`** — Controls the source track transport. *(Clicking **`Stop`** also immediately silences every currently playing chop with a click-free fade!)*

3. **Unified Timeline (Center):**
   - Monochrome waveform showing your sample.
   - **Top ruler:** Inline **Beat / Warp Grid** markers (`1.1`, `1.2`, `1.3`...).
   - **Chop markers:** Labeled with the key that plays each chop (e.g., `C2`, `D2`, `E2`). The selected chop is highlighted.

4. **Per-Chop Inspector Strip (Lower Middle):**
   - Fine-tune only the currently selected chop: `START`, `END`, `GAIN`, 4 rotary **ADSR knobs** (`A`, `D`, `S`, `R`), `Reverse`, `Hold | Trigger`, `Mono | Poly`, and `Learn Key`.

5. **Adaptive Keyboard View (Bottom):**
   - Either the **MIDI Piano** strip (`25/49/61/88` keys) or the dedicated **QWERTY Piano-Row** view (`A–;` white keys, `W–P` black keys, `Z/X` octave shift).

---

## 3. Core Workflows (Step by Step)

### A. Loading a Sample
1. **Drag and drop** any `WAV`, `FLAC`, `MP3`, or `AIFF` file onto the window—or click **`Browse Audio File...`**.
2. The sample loads quietly off the audio thread at its **original tempo and pitch**.
3. One starter chop covering the full sample is placed on **`C2`** so you can immediately preview it.
4. A moment later, the **`KEY`** badge updates automatically in the header.

---

### B. Chopping Workflow 1 — Bar / Beat & Equal Slicing (`Set Slicer`)
Best when you want an instant playable kit:
1. If you know the sample's BPM, enter it in the **`BPM`** box in the toolbar (default `120.0`).
2. Click **`Set Slicer`** (or press **`Ctrl+G`**).
3. Choose either:
   - **By Bar / Beat (locked to BPM):** `Per 2 Bars (8 beats)`, `Per Bar (4 beats)`, `Per 1/2 Bar (2 beats)`, `Per Beat (1 beat)`, `Per 1/2 Beat (1/8)`, or `Per 1/4 Beat (1/16)` — e.g., an exact 8-bar sample slices into **8 chops locked right on every bar boundary**.
   - **Equal Count (ignore BPM):** `4`, `8`, `16`, or `32` equal chops.
4. Chops are mapped chromatically starting at **`C2`**.
5. Don't like the split? Press **`Ctrl+Z`** once to undo the entire slice in a single step.

---

### C. Chopping Workflow 2 — Play-and-Tap (`Arm / Live Slice`)
Best when you want to chop *by ear* while listening to the groove:
1. Click **`Arm / Live Slice`** (or press **`Ctrl+R`**). The playhead and armed banner turn red.
2. Press **`Space`** (or click **`Play`**) to play the sample continuously.
3. While it plays, tap **any MIDI key or QWERTY key** (`A`, `S`, `D`, `F`, etc.) whenever you hear a moment you want to slice:
   - Each tap drops a chop marker at the live playhead and binds it to the key you pressed.
   - Each chop automatically runs until the next chop's start marker (or the end of the track).
   - Tapping a key that already has a chop overwrites its cue point with the new playhead position.
4. When you're happy, click **`Arm / Live Slice`** again (or press **`Esc`**) to disarm. Now tapping those keys **plays your chops**!

> **Good to know:** Switching into **`Keyboard Mode`** (via button or **`Tab`**) automatically disarms `Live Slice`, so you never accidentally overwrite a chop when you just wanted to play it.

---

### D. Chopping Workflow 3 — Precision Editor Chopping
Best for tightening individual start/end points:
- **Add a chop:** **Double-click** anywhere on the waveform (or press **`Ctrl+B`** at the playhead). It auto-assigns to the next unused key.
- **Select a chop:** Click inside it on the waveform, or press **`↑` / `↓`** (or **`[` / `]`**).
- **Trim start/end:** Drag the left or right edge handle of a chop marker.
- **Delete selected chop:** Press **`Delete`** or **`Backspace`**.
- **Zoom & scrub:** Scroll the mouse wheel (or **`+` / `-`** to zoom, **`Ctrl+0`** to reset zoom). Drag the top ruler or press **`←` / `→`** to move the playhead.
- **Undo / Redo:** **`Ctrl+Z`** / **`Ctrl+Y`** (or **`Ctrl+Shift+Z`**).

---

### E. Remapping Chops to Custom Keys (`Learn Key`)
Useful if you want drum-pad style layouts or want to skip a broken key on your controller:
1. Select the chop you want to move.
2. Click **`Learn Key`** in the Per-Chop Inspector Strip.
3. Press the destination key on your on-screen piano.
4. The chop moves there cleanly (swapping places if another chop was already on that key) without changing its audio bounds. Press **`Esc`** to cancel.

---

### F. Playing Chops: `Chop Mode` vs. `Keyboard Mode`
- **`Chop Mode` (default):** Each key plays a *different* chop (`A`/`C2`, `W`/`C#2`, `S`/`D2`, etc.).
- **`Keyboard Mode`:** Select one chop and toggle **`Keyboard Mode`** (or press **`Tab`**). Now the *entire* keyboard plays that single chop pitched chromatically so you can play melodies or bass lines with it.
  - The bottom `C` of your active octave (`baseOctave`) plays at natural **`0 st`** pitch.

#### QWERTY Piano-Row Layout
When **`QWERTY`** view is selected in the header:
- **White keys:** `A` `S` `D` `F` `G` `H` `J` `K` `L` `;`
- **Black keys:** `W` `E` &nbsp; `T` `Y` `U` &nbsp; `O` `P`
- **Octave down / up:** `Z` / `X`

---

### G. Shaping Each Chop (Per-Chop Strip)
Select any chop to shape it independently:
- **ADSR Knobs (`A`, `D`, `S`, `R`):**
  - Drag **up/down** on a knob to adjust.
  - Hold **`Shift`** while dragging for fine control.
  - **Double-click** any knob to reset to default.
- **`GAIN`:** Adjusts the chop's volume (`dB`).
- **`Reverse`:** Plays the chop backward from its End handle to its Start handle.
- **`Hold | Trigger`:**
  - **`Hold`:** Chop stops (enters Release) as soon as you let go of the key.
  - **`Trigger`:** One tap plays the chop all the way to its End handle. *(Use **`Stop`** or **`Enter`** to silence it early.)*
- **`Mono | Poly`:**
  - **`Mono`:** Each new chop cleanly cuts off the previous chop (MPC-style, with a smooth click-free fade).
  - **`Poly`:** Multiple chops can overlap and ring out together.

---

### H. Global Pitch & Time-Stretching (`Spectral` vs. `Varispeed`)
Use the **`PITCH`** control in the top toolbar to transpose your sample globally (`-24` to `+24 st`; double-click resets to `0 st`):

- **`Spectral` (Default — Consistent Length):**
  - Powered by **Signalsmith Stretch**.
  - Pitching up/down globally (or playing melodies in **`Keyboard Mode`**) **keeps the exact same chop length and timing**—great for staying locked to your groove!
  - At extreme stretch ratios, produces a smooth, dreamy smeared texture.
- **`Varispeed` (Classic Tape / Vinyl / MPC):**
  - Pitch moves together with speed (pitching up plays faster/shorter; pitching down plays slower/longer).
  - Zero phasing artifacts and tiny CPU usage.

---

### I. Beat / Warp Grid & `Warp Lock`
- The small flags along the **top ruler** (`1.1`, `1.2`, `1.3`...) are your inline **Warp Markers**—always right on the same timeline as your chops (no separate Beat Grid window).
- Drag flags horizontally to align bar/beat markers by ear.
- Toggle **`Warp Lock: ON`** in the toolbar when you want to focus purely on chopping without accidentally nudging warp flags.

---

### J. Finding Bass Lines, Chords & Top Notes (`Spectrum` Inspector)
Instead of heavy AI stem separation, Sampler includes a built-in **Wave Candy-style high-resolution spectrogram heatmap**:

1. Click **`Spectrum`** in the top-right header bar to open the drawer.
2. Pick a **frequency range preset** (switches instantaneously with zero recomputation):
   - **`Bass`** (`20 – 250 Hz`) — sub & bass lines
   - **`Mid`** (`150 – 1,200 Hz`) — chords, keys, guitars, vocals
   - **`Top`** (`800 – 6,000 Hz`) — lead melodies & upper harmonics
   - **`Full`** (`20 – 12,000 Hz`) — whole track overview
3. **Reading the heatmap:**
   - **Bright horizontal lines** = sustained musical notes & harmonics (brighter = louder).
   - **Vertical stripes** = sharp drum hits / transients.
4. **Optional `Note Guide` overlay:**
   - Highlights likely sustained notes right over the heatmap (deliberately tuned to show *extra* candidates rather than accidentally hiding a real bass note—the full heatmap stays visible underneath so your ear is always the final judge).
5. **Hover & Audition by Ear:**
   - **Hover** over any bright band to see the exact **note, octave, Hz, and cents offset** (e.g., `F1 · 43.7 Hz · +4¢`).
   - With **`Ref Sine: ON`**, **click and hold** any line to hear a quiet reference sine tone at that exact pitch so you can verify it immediately!

---

### K. Drums Mode (16-Slot Grid) & Choke Groups *(Designed — Wireframe Board 06)*
When you switch the header toggle to **`Drums`**, the workspace switches to a fixed **4×4 (16-slot) drum grid** paired with the bottom **MIDI Piano** or **QWERTY** view.

- **One mode per instance:** Each plugin instance runs either **Sampler** or **Drums**. In FL Studio, open a second instance if you want chops and drums running side by side (this also gives you separate mixer tracks, EQ, and MIDI patterns).
- **Loading drum hits:** Drag and drop any `WAV`, `FLAC`, `MP3`, or `AIFF` one-shot onto any pad slot (or directly onto a key).
- **Manual key mapping (`Learn Key`):** Select a pad, click **`Learn Key`**, and press any MIDI key or QWERTY key to assign it manually. Click **`Clear Slot`** to empty a pad.
- **Per-pad controls:** `GAIN`, `PITCH`, 4 rotary **ADSR knobs** (`A`, `D`, `S`, `R`), `Reverse`, `Hold | Trigger`, **Mute (`M`) / Solo (`S`)**, and **`Choke Group`**.

#### How Choke Groups Work (`None | A | B`)
A **Choke Group** makes one drum pad **immediately cut off** any other playing pad in the same group (with a tiny click-free fade):

- **`None` (default):** The pad rings out completely and never stops or gets stopped by another pad. Use this for **kicks, snares, claps, rimshots, and crashes**.
- **`A` / `B`:** Two independent cut-off groups. Whenever you trigger a pad assigned to **Group `A`**, any *other* pad in Group `A` stops instantly.
  - **Classic example — Hi-Hats:** Put both **Closed HH** and **Open HH** in **Group `A`**. When the open hi-hat rings out and you hit the closed hi-hat, the open hat stops immediately—just like a real drummer clamping the cymbals shut.
  - **Second example — 808s / Percussion (`Group B`):** Put two overlapping percussion hits or long 808s in **Group `B`** so they stay tight and never muddy each other, without affecting your hi-hats in Group `A`.

---

## 4. Keyboard Shortcuts Cheat Sheet

All shortcuts below work in **both** MIDI Piano and QWERTY modes whenever the plugin window has focus:

| Shortcut | Action |
| :--- | :--- |
| **`Space`** | **Play / Stop** source track *(stops all playing chops, silences `Ref Sine`, and resets playhead to `0:00`)* |
| **`Enter`** | **Stop all playing chops**, silence `Ref Sine`, and reset playhead to `0:00` |
| **`←` / `→`** | Scrub playhead back / forward (`0.5 s`; hold `Shift` = `0.05 s`, `Ctrl` = `2.0 s`) |
| **`Home` / `End`** | Jump playhead to start / end of sample |
| **`↑` / `↓`** or **`[` / `]`** | Select previous / next chop |
| **`+` / `-`** | Zoom timeline in / out |
| **`Ctrl+0`** | Reset timeline zoom to fit entire sample |
| **`Ctrl+B`** | Drop a new chop marker at the playhead |
| **`Ctrl+R`** | Toggle **`Arm / Live Slice`** |
| **`Ctrl+G`** | Open **`Set Slicer`** menu |
| **`Ctrl+L`** | Toggle source track **Loop** |
| **`Tab`** | Switch **`Chop Mode` ↔ `Keyboard Mode`** *(auto-disarms `Live Slice`)* |
| **`Delete` / `Backspace`** | Delete selected chop |
| **`Ctrl+Z`** | Undo |
| **`Ctrl+Y` / `Ctrl+Shift+Z`** | Redo |
| **`Esc`** | Disarm `Live Slice` / cancel `Learn Key` |

---

## 5. Saving & Reloading Sessions
When you save a project in your DAW (FL Studio / CLAP / VST3), Sampler automatically saves:
- The loaded audio file path
- All chops (bounds, key map, ADSR, gain, reverse, Hold/Trigger, Mono/Poly)
- Inline warp markers
- Global stretch algorithm, stretch ratio, and global pitch
- Active playback mode and keyboard view configuration (`MIDI` vs `QWERTY`, key count, octave)

If a sample file was moved or deleted before reopening the project, Sampler loads safely without crashing and displays a clear non-modal error message.

---

## 6. Troubleshooting & Diagnostics Log
Sampler writes a lightweight activity log automatically (capped at 2 MB) to:

```text
C:\Users\<YourName>\AppData\Roaming\Chopper\diagnostics.log
```

It records which host loaded the plugin, loaded sample paths, detected key, global shortcuts, `Set Slicer` and `Live Slice` drops (with exact sample positions), and audio-thread MIDI triggers (`note`, `chopId`, `[startSample, endSample]`, and `pitch`). If anything ever behaves unexpectedly, check this log first!
