# E1073 Design Document

**Document Status:** Draft v0.1 (Architecture & MVP Scope)  
**Target Formats:** `CLAP` (primary), `VST3`, `Standalone`  
**Stack:** C++20 · CMake · JUCE 8 · `clap-juce-extensions`  
**Sonic Reference:** Slate Digital **FG-N** (A/B reference for Class A weight & analog feel; **classic single-mid 1073 layout**)  
**Companion Docs:** [user-workflow.md](./user-workflow.md) · [use-cases.md](./use-cases.md)

---

## 1. Product Vision & Principles

**E1073** is a faithful, musically alive software emulation of the **Neve 1073** Class A preamp and 3-band inductor equalizer, built in the EssentialSounds monorepo.

Core design principles:
1. **Classic 1073 ergonomics:** Honor the iconic single-mid 3-band EQ + 18 dB/oct HPF + switched preamp gain workflow. Constrain choices to musical, broad tonal moves rather than surgical parametric sweeps.
2. **Never sound "digital":** Prioritize anti-aliasing (oversampling + optional ADAA), stateful magnetic hysteresis, decramped high-frequency filters, and asymmetric Class A nonlinearity over cheap memoryless saturation.
3. **Modular, upgradeable DSP chain:** Mirror the physical 1073 hardware blocks in C++ interfaces from day one so we can ship a fast, convincing **gray-box MVP** and upgrade individual blocks to **WDF / Jiles–Atherton** models without rewriting the plugin.
4. **Evidence-backed tuning:** Measure frequency response, phase rotation, harmonic spectra (2nd vs. 3rd ratio), aliasing floor, and the 50 Hz HPF + 60 Hz shelf resonant bump in headless `CTest` suites alongside A/B listening against Slate FG-N.

---

## 2. Scope Matrix (MVP vs. Upgrade Path vs. Out of Scope)

### Included in MVP (Wave 1 — Gray-Box Modular Engine)
| Block / Feature | Spec | Notes |
| :--- | :--- | :--- |
| **Plugin Formats** | `CLAP`, `VST3`, `Standalone` | Shared monorepo CMake setup |
| **Input Stage** | `Mic` / `Line` switch + Impedance (`300 Ω` / `1.2 kΩ` for Mic, `10 kΩ` for Line) | Changes HF damping and gain range |
| **Preamp Gain (Red Knob)** | Stepped: Mic `+20` to `+80 dB` (5 dB steps); Line `−10` to `+20 dB` (5 dB steps) | Couples gain to saturation character (models reduced negative feedback) |
| **High-Pass Filter (B182)** | `Off`, `50`, `80`, `160`, `300 Hz` @ `18 dB/oct` | 3rd-order minimum-phase; interacts with Low Shelf |
| **Low Shelf (B205)** | `Off`, `35`, `60`, `110`, `220 Hz`, `±16 dB` | Broad RC shelving curve (~6 dB/oct transition) |
| **Mid Bell (B211)** | `Off`, `0.36`, `0.7`, `1.6`, `3.2`, `4.8`, `7.2 kHz`, `±18 dB` | Single mid band; proportional/interactive Q |
| **High Shelf (B205)** | Fixed `12 kHz`, `±16 dB` | Decramped / oversampled to stay open & musical |
| **EQ Bypass (`EQL`)** | On/Off toggle | Bypasses EQ & HPF while keeping preamp/iron color |
| **Phase Invert (`Ø`)** | 180° polarity flip | Classic channel-strip utility |
| **Output Level & Iron (LO1166)** | Continuous output trim + subtle output transformer saturation/hysteresis | Allows driving preamp hard while level-matching output |
| **Oversampling Selector** | `2×` / `4×` / `8×` (default `4×`) | Suppresses harmonic aliasing in nonlinear stages |
| **Analog Nuance Toggles** | Subtle L/R component drift (`ON` default) + optional Noise Floor (`OFF` default) | Adds stereo depth without forced hiss |
| **Global Bypass / Mix** | Clean input/output bypass (gain-matched A/B) | Essential for honest FG-N / bypass comparisons |

### Planned Upgrade Path (Wave 2 — White-Box / Higher Realism)
Each block below swaps directly behind its Wave 1 interface:
- **Jiles–Atherton Hysteresis (`OutputIronStage` & `InputTransformerStage`):** Full stateful B–H loop with minor-loop memory and DC-bias asymmetry (~70 mA LO1166 gapped core).
- **WDF Mid Inductor (`MidInductorStage` via `chowdsp_wdf`):** Physical RLC network with core loss and level-dependent inductance shift.
- **Inter-Stage Impedance Coupling:** Explicit loading interaction between switched BA283/BA284 gain blocks, passive filter networks, and transformer secondaries.
- **Dynamic +24 V Rail Sag:** Envelope-dependent bias/headroom modulation on heavy transients.
- **Antiderivative Antialiasing (ADAA):** Paired with oversampling for ultra-clean drive at lower oversampling factors.

### Explicitly Out of Scope
- Dual mid-band EQ (sticking to the classic single-mid 1073, not FG-N's 1081-style dual mid).
- Continuous sweeping frequency knobs (fixed hardware frequencies are part of the 1073 identity).
- Neural/black-box capture requiring physical hardware measurements (no hardware unit available).
- Built-in compressor, de-esser, or multi-module rack.

---

## 3. Modular DSP Architecture

The DSP graph mirrors the physical 1970 Neve 1073 signal path. Every stage implements a minimal C++ interface (`prepare()`, `reset()`, `processBlock()`), wrapped inside the shared oversampling block for all nonlinear and high-frequency stages:

```mermaid
flowchart LR
    IN["Input (Audio)"] --> OS_UP["Oversample Up (2x / 4x / 8x)"]
    OS_UP --> XIN["InputTransformerStage (Impedance + HF Damping + Soft Sat)"]
    XIN --> PRE["PreampStage (BA283/BA284 Class A, Gain-Coupled Feedback)"]
    PRE --> HPF["HighPassStage (B182 3rd-Order 18 dB/oct)"]
    HPF --> SHLF["ShelfStage (B205 Low + Fixed 12 kHz High)"]
    SHLF --> MID["MidInductorStage (B211 Proportional-Q Bell)"]
    MID --> OUTDRV["OutputDriverStage (Class A Trim + Rail Soft-Limit)"]
    OUTDRV --> XOUT["OutputIronStage (LO1166 LF Hysteresis + Peak Rounding)"]
    XOUT --> OS_DN["Oversample Down"]
    OS_DN --> POL["Phase / Bypass / Level"]
    POL --> OUT["Output (Audio)"]
```

### Why EQ Sits Between Preamp and Output Iron
Placing `HighPassStage`, `ShelfStage`, and `MidInductorStage` *between* `PreampStage` and `OutputIronStage` reproduces the signature 1073 behavior:
- Boosting the **60 Hz Low Shelf** with the **50 Hz HPF** engaged strips sub-rumble *before* hitting the LO1166, driving a tight, punchy bump into magnetic saturation without wasting headroom.
- Boosting the **12 kHz High Shelf** lifts both the dry air and the upstream Class A harmonics generated in `PreampStage`—just like the real hardware.

---

## 4. Tech Stack & Modeling Tradeoffs

| Approach | Pros | Cons | Verdict |
| :--- | :--- | :--- | :--- |
| **Gray-Box Behavioral (Wave 1)** | Low CPU, stable, fast to tune, easy to test headlessly in `CTest`, nails ~85–90% of character immediately | Approximates inter-stage impedance loading initially | **Chosen for MVP**, behind swappable block interfaces |
| **WDF / Physical (`chowdsp_wdf`) (Wave 2)** | Authentic component interaction, passive RLC inductor & transformer loading | Higher implementation complexity, implicit nonlinear solvers, steeper tuning curve | **Planned drop-in upgrade** for `MidInductorStage` & transformers |
| **Black-Box / Neural (NAM-style)** | Exact match to one physical unit | Requires physical hardware to capture every knob state; poor continuous EQ generalization | **Rejected** (no target hardware) |

### Anti-Digital Engineering Checklist
- **No raw Nyquist cramping:** EQ stages run inside the oversampled domain (or use decramped analog prototypes) so the 12 kHz shelf stays open at 44.1/48 kHz.
- **No memoryless harsh fuzz:** Oversampling defaults to `4×` (selectable `2×` / `4×` / `8×`) with gentle asymmetric Class A waveshaping.
- **Stateful iron behavior:** Even Wave 1's `OutputIronStage` uses frequency-weighted saturation (stronger flux at low frequencies) + subtle dynamic peak rounding—not a flat static `tanh`.
- **Subtle L/R component drift:** Deterministic ±0.5–1.5% micro-offsets on L vs. R filter corners/bias so stereo buses gain organic width.
- **Parameter smoothing:** All continuous trims and EQ gains are smoothed to prevent zipper noise.

---

## 5. Verification & Test Harness (`CTest`)

Headless tests (`E1073Tests`) verify DSP behavior automatically before DAW listening:
1. **Linear EQ Curve Verification:** Magnitude and phase response checks for all HPF, Low Shelf, Mid Bell, and 12 kHz High Shelf settings.
2. **Resonant HPF Trick Test:** Confirms `50 Hz HPF + 60 Hz Low Shelf boost` produces a clean peak above 50 Hz while attenuating sub-35 Hz rumble.
3. **Proportional-Q Check:** Confirms the `MidInductorStage` narrows smoothly as boost/cut approaches ±18 dB compared to gentle ±3 dB moves.
4. **Harmonic Profile Check:** Confirms Class A stages generate musical even-order (2nd/4th) harmonics under moderate drive, increasing as the stepped preamp knob rises.
5. **Aliasing Floor Test:** High-frequency sine sweep under heavy drive verifies `4×` oversampling keeps folded-back spurs well below the audible floor.
6. **Zero-NaN / Stability / Bypass:** Stress tests across sample rates (`44.1`, `48`, `96 kHz`), extreme gain/EQ combos, and abrupt parameter changes.

---

## 6. UI Direction (Wireframe Sync)

See the Penpot wireframe on the connected session (`e1073` — horizontal classic Neve 1073-inspired rack strip):
- **Palette:** Classic RAF blue-grey faceplate, chunky **red** stepped preamp knob, dark charcoal/silver dual-concentric EQ knobs, matte silver toggles, warm amber LED/meter accents.
- **Left-to-right signal flow:** Matches the actual audio path (`INPUT / PREAMP` → `HIGH / MID / LOW EQ` → `HPF` → `OUTPUT / METER / UTILITY`).
- **Compact & legible:** Single horizontal rack unit layout so multiple instances feel natural in a DAW, with subtle utility controls (`OS`, `Drift`, `Noise`, `Bypass`) tucked cleanly into a slim top/right utility bar.
