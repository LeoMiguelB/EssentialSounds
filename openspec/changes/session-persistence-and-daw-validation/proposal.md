# Proposal

## Why
Producers expect every sample path, chop boundary, ADSR setting, warp marker, stretch configuration, and adaptive keyboard preference to survive saving and reopening a DAW project (**FL Studio 2024+ CLAP**, VST3, or Standalone).

## What Changes
- Implement `ValueTree`/XML serialization in `SamplingPluginAudioProcessor::getStateInformation` and `setStateInformation` (`src/PluginProcessor.cpp`).
- Restore loaded sample files asynchronously on project reload while preserving restored chops and warp markers.
- Document and track the final Windows build, RT-safety audit, and end-to-end FL Studio 2024+ CLAP smoke test across `UC-01`–`UC-10`.

## Capabilities

### New Capabilities
- `session-persistence`: Saves and restores complete sampling sessions reliably across DAW project save/reload cycles.

### Modified Capabilities
- None.

## Impact
- **Modified files:** `src/PluginProcessor.cpp` (done).
- **Remaining:** Windows toolchain build verification, RT-safety review, and FL Studio 2024+ CLAP smoke test.
