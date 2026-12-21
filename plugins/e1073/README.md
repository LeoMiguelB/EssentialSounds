# E1073

A classic Neve 1073-inspired Class A preamp and 3-band inductor equalizer (`CLAP` · `VST3` · `Standalone`) in the EssentialSounds monorepo.

## Signal Flow

`Input Transformer` → `BA283/BA284 Class A Preamp` → `B182 3rd-Order HPF` → `B205 Low & 12 kHz High Shelves` → `B211 Proportional-Q Mid Bell` → `LO1166 Output Iron`

All nonlinear and EQ stages run inside selectable `2× / 4× / 8×` oversampling (default `4×`) with optional subtle L/R component **Drift** (`ON` by default) and analog **Noise** floor (`OFF` by default).

## Docs

- [Design Document](docs/design-doc.md)
- [User Workflow](docs/user-workflow.md)
- [Use Cases](docs/use-cases.md)

## Build & Test (Windows)

```powershell
cmake -S . -B build
cmake --build build --config Release --target E1073_CLAP E1073Tests
ctest --test-dir build -C Release -R E1073Tests --output-on-failure
```
