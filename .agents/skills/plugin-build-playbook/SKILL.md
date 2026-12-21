---
name: plugin-build-playbook
description: >-
  Non-strict monorepo guideline for creating, designing, planning, implementing,
  testing, and iterating on audio plugins and features in EssentialSounds.
  Consult this skill automatically when starting a new plugin, shaping a new
  feature, writing design docs or OpenSpec proposals, setting up testing or
  build/install loops, or extracting a feature into its own plugin.
---

# Plugin Build Playbook (Guideline)

Use this as a **lightweight guideline and checklist of things worth considering**,
not a rigid gate. Skip, reorder, or scale down steps when a task is small or
already well-defined.

## Core Principles

- **Feature-first OpenSpec:** Tickets and OpenSpec proposals should capture
  **behavioral, user-facing features**—not minuscule horizontal plumbing layers
  (e.g., separate "loader", "model", and "UI strip" tickets). OpenSpec works
  best on features that describe observable behavior end to end.
- **Prove feasibility & look for domain shortcuts early:** Before building
  heavy machinery, check if a simpler workflow solves the real producer need
  (e.g., a Wave Candy-style spectrogram heatmap instead of ML stem separation).
- **Prefer real evidence over blind debugging:** Real-time-safe diagnostic logs
  and fast headless tests catch regressions early and avoid trial-and-error
  loops in the DAW.
- **Keep it focused:** Explicitly record what is *out of scope* or *deferred*
  so MVPs stay small and easy to finish.

---

## Lifecycle Phases to Consider

### 1. Research & Reference Annotation
- Start from a reference/competitive breakdown when exploring a new plugin idea.
- Explicitly note what you **want (MVP)**, **don't want (out-of-scope)**, and
  **park for later** (e.g., plugin formats, DSP polish).

### 2. Feasibility Check & Tech Tradeoffs
- Verify core technical problems have viable open-source/library options
  (weighing quality, CPU cost, complexity, and licensing).
- Ask how the user *actually* solves the problem today—real workflows often
  reveal a much simpler MVP.

### 3. Design Docs & Evidence-Backed Stack
- Capture `design-doc.md`, `use-cases.md`, and `user-workflow.md` (with
  diagrams where helpful) under `plugins/<name>/docs/`.
- When documenting the tech stack, **contrast considered options with evidence**
  rather than just listing the final choice.

### 4. Wireframes & Reference Assets
- Create Penpot wireframes for key views and keep them synced as design docs
  change (e.g., knobs vs. sliders, live-slice behavior).
- When a wireframe can only approximate a visual (e.g., a spectrogram heatmap),
  save the **reference screenshot** in `docs/reference/` and leave an **explicit
  note for future agents** on both the doc and the Penpot board.

### 5. Feature-Based Breakdown
- Group work into **behavioral, user-facing features** that map cleanly 1:1 to
  OpenSpec changes.
- Organize features into dependency waves so independent work can run in
  parallel without merge conflicts.

### 6. Monorepo & Toolchain Setup
- Place each plugin in `plugins/<name>/` with its own `openspec/`, `docs/`, and
  test target.
- Keep `.gitignore` covering build directories (`build/`, `_deps/`, `out/`) and
  compiled artifacts.
- Confirm the local toolchain (CMake / MSVC / Ninja) works early.

### 7. OpenSpec Propose & Validate
- Propose and validate (`openspec validate`) each feature change before
  implementing.
- For a new plugin, start with a build scaffold change (e.g., CMake + JUCE +
  CLAP) so downstream features have a compiling target.

### 8. Hybrid Parallel Implementation
- Split work by risk: keep core interfaces, integration, and reviews with the
  orchestrator; delegate well-scoped leaf modules in parallel to faster/lower-cost
  workers when helpful.
- Match approval gates to the user's comfort level (check in early, loosen
  once the pattern is proven).

### 9. Testability & Fast Feedback Harness
Consider setting these up early rather than waiting for the first hard bug:
- **Real-time-safe diagnostic logging** (`diagnostics.log`) so input, audio,
  and state bugs are diagnosed from logs instead of guessing.
- **Headless automated tests** (`CTest`) updated alongside every feature and
  bug fix to prevent regressions.
- **Standalone Debug build (`.exe`)** with an optional `#if JUCE_DEBUG`
  preloaded sample for quick testing outside the DAW.
- **CLAP symlink** from `C:\Program Files\Common Files\CLAP\<Name>.clap` to the
  Release build output, rebuilding **both** Release `.clap` and Debug `.exe`
  when shipping changes (so the DAW never runs a stale copy).

### 10. Test & Iterate Loop
- User tests in Standalone and the DAW (plus real hardware controllers if
  applicable).
- Loop: report bug/friction -> inspect `diagnostics.log` -> fix -> add or
  update regression test -> rebuild both targets -> verify.
- Stay open to simplifying UX assumptions discovered in real use (e.g., global
  vs. per-slice controls, native OS file picker vs. custom browser drawer,
  removing redundant labels).

### 11. Documentation & Branding
- Maintain a beginner-friendly `USER-MANUAL.md` covering practical workflows
  and domain terms (written for someone who has never used the plugin).
- Keep a concise `README.md`.
- For official plugins, consider generating a simple meaningful icon saved in
  `assets/` + `docs/reference/` and embedded into the build.

### 12. OpenSpec Sync, Archive & Git Hygiene
- Run `openspec sync` / archive completed changes so main specs reflect what
  was actually built.
- Verify `.gitignore` excludes build/binary artifacts before committing and
  pushing.

### 13. Extraction / Spin-Off (Optional)
- When a feature develops into its own distinct workflow (like Drums out of
  Chopper), extract it into its own `plugins/<new-name>/` project with its own
  OpenSpec directory and test target.

---

## Anti-Patterns to Watch For

- **Horizontal micro-tickets:** Splitting one feature into tiny plumbing tickets
  fights OpenSpec—combine them into one behavioral feature spec.
- **Skipping logs & tests until later:** Leads to guessing and regression loops
  (e.g., lost keybinds or wrong chop bounds).
- **Copying plugin binaries manually:** Easy to end up testing a stale build;
  prefer a symlink to the build output and rebuild both targets together.
- **Overbuilding UI:** Favor native/simple controls (e.g., OS file dialog) over
  custom built-in widgets when the simple version covers the workflow.
