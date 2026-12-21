# E1073 Use Cases (OpenSpec Feature Map)

Each use case below corresponds to an observable, user-facing feature that can map cleanly to a future OpenSpec change under `plugins/e1073/openspec/`.

| ID | Feature / Use Case | User-Observable Behavior | Dependency Wave |
| :--- | :--- | :--- | :--- |
| **UC-01** | **Plugin Build Scaffold** | Compiles `E1073.clap`, `E1073.vst3`, `E1073.exe`, and `E1073Tests` from the monorepo with pass-through audio and APVTS parameter skeleton. | Wave 0 (Foundation) |
| **UC-02** | **Preamp Gain Staging & Input Impedance** | Switching `MIC/LINE`, `300 Ω/1.2 kΩ`, and stepping the red `GAIN` knob changes both gain and harmonic coloration (more saturation as negative feedback decreases). | Wave 1 (Core DSP) |
| **UC-03** | **Classic 3-Band EQ & 3rd-Order HPF** | Fixed-frequency `B182` HPF (18 dB/oct), `B205` Low/High shelves, and `B211` proportional-Q Mid Bell work accurately, including the `50 Hz HPF + 60 Hz Low Shelf` punch bump and `EQL` bypass. | Wave 1 (Core DSP) |
| **UC-04** | **Output Driver & LO1166 Iron Saturation** | Continuous `OUTPUT` trim lets users drive the preamp and level-match output while low-frequency energy triggers smooth magnetic rounding and peak density. | Wave 1 (Core DSP) |
| **UC-05** | **Anti-Digital Nuances (OS, Drift, Noise)** | Selectable `2×/4×/8×` oversampling suppresses aliasing; `Drift` adds subtle L/R analog variance; `Noise` adds an optional low-level analog floor. | Wave 1 (Core DSP) |
| **UC-06** | **Classic Rack UI & Diagnostics** | Horizontal RAF blue-grey rack faceplate matching the Penpot wireframe with smooth knobs, concentric selectors, LED level meter, and `diagnostics.log` support. | Wave 2 (UI) |
| **UC-07** | **White-Box DSP Upgrade (WDF + Jiles–Atherton)** | Drop-in replacement of `MidInductorStage` and `OutputIronStage` with physical RLC/WDF and stateful Jiles–Atherton hysteresis models, validated against the Wave 1 `CTest` suite. | Wave 3 (Realism) |
