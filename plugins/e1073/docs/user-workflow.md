# E1073 User Workflow & Control Layout

Companion to [design-doc.md](./design-doc.md) and [use-cases.md](./use-cases.md).

---

## 1. Signal-Flow Layout (Left → Right)

The faceplate follows the physical Neve 1073 signal flow from input to output:

1. **Input / Preamp Section**
   - `MIC / LINE` mode switch (plus `300 Ω / 1.2 kΩ` mic impedance toggle)
   - Chunky **red stepped `GAIN` rotary** (`+20` to `+80 dB` Mic; `−10` to `+20 dB` Line, 5 dB steps)
   - `PAD` / `Ø` (polarity invert) toggles
2. **Equalizer Section (Classic Single-Mid 1073)**
   - **High Shelf (B205):** Fixed `12 kHz`, `±16 dB`
   - **Mid Presence Bell (B211):** `Off / 360 / 700 / 1.6k / 3.2k / 4.8k / 7.2k Hz`, `±18 dB` (dual-concentric: outer ring selects frequency, inner knob sets gain)
   - **Low Shelf (B205):** `Off / 35 / 60 / 110 / 220 Hz`, `±16 dB` (dual-concentric)
   - **High-Pass Filter (B182):** `Off / 50 / 80 / 160 / 300 Hz` @ `18 dB/oct`
   - `EQL` toggle (engages/bypasses EQ + HPF while leaving preamp/iron active)
3. **Output & Utility Section**
   - Continuous **`OUTPUT`** trim knob (`−24` to `+12 dB`) so you can drive the preamp hard and level-match
   - Peak / VU-style LED bar meter (shows input/output saturation sweet spot)
   - Slim utility strip: **Oversampling** (`2× | 4× | 8×`), **Drift** (subtle L/R mismatch), **Noise** (optional analog floor), **Bypass**

---

## 2. Core Producer Workflows

### A. Kick Drum Punch (The 50 Hz HPF + 60 Hz Shelf Trick)
1. Set `LINE` mode, moderate `GAIN` (`+5` to `+10 dB`) to warm the transients.
2. Engage `HPF = 50 Hz` (cuts sub-rumble @ 18 dB/oct).
3. Boost `LOW SHELF = 60 Hz` by `+4` to `+8 dB`.
4. Trim `OUTPUT` to match bypass loudness — listen for focused chest thump feeding cleanly into the LO1166 iron.

### B. Snare Crack & Body
1. Engage `HPF = 80 Hz` to keep kick bleed out.
2. Boost `MID BELL = 4.8 kHz` (`+3` to `+6 dB`) for aggressive snap; the proportional Q tightens naturally as you push further.
3. Add a touch of `LOW = 220 Hz` if the shell needs weight.

### C. Vocal Warmth & Presence
1. Push `GAIN` until the amber LED kisses the sweet spot for subtle Class A even-order thickness.
2. Engage `HPF = 80 Hz` or `160 Hz`.
3. Gentle `HIGH = 12 kHz` (`+1` to `+3 dB` — careful past `+4 dB`, as it reaches down into 3–6 kHz).
4. Optional: dip `360 Hz` slightly to clear boxiness.

### D. Mix-Bus / Color Box (EQ Bypassed)
1. Turn `EQL` off (bypasses EQ + HPF only).
2. Keep `Drift` on for subtle L/R analog width.
3. Drive `GAIN` gently and compensate with `OUTPUT` for pure transformer + Class A glue.
4. A/B against Slate Digital FG-N at matched output loudness.
