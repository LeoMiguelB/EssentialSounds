# Design

## Context
Final feature change tying together `t01` and Features 1–5.

## Decisions
- Use `juce::ValueTree` (`SamplerSession`, version `1`) converted via `createXml()` / `copyXmlToBinary()` for clean, human-debuggable, forward-compatible plugin state.
- Pass `preserveExistingChops = true` into `loadSampleFile()` during `setStateInformation` so async decoding never clobbers restored chops or warp markers.
