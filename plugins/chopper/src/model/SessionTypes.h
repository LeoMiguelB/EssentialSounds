#pragma once

#include "model/SampleAsset.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct WarpMarker
{
    double samplePos = 0.0;
    double beatPos = 0.0;
};

enum class StretchAlgorithm
{
    Varispeed,
    Spectral
};

struct StretchSettings
{
    StretchAlgorithm algorithm = StretchAlgorithm::Spectral;
    float ratio = 1.0f;          // 1.0 = original speed
    float pitchSemitones = 0.0f; // Global pitch shift (-24..+24 st)
};

enum class PlaybackMode
{
    Chop,
    Keyboard
};

enum class ChopPlaybackBehavior
{
    Hold,
    Trigger
};

enum class ChopEndBehavior : uint8_t
{
    StopAtRegion = 0, // Default: stop at chop end (or start in reverse)
    PlayThrough  = 1  // Continue past chop region until next note / stop / sample end
};

enum class DeclickMode : uint8_t
{
    Off    = 0, // Raw cut boundaries
    Soft   = 1, // ~5 ms fade-in / ~10 ms fade-out (default)
    Smooth = 2  // ~15 ms fade-in / ~30 ms bleed fade-out past end marker
};

enum class VoiceMode
{
    Mono,
    Poly
};

struct AdsrParams
{
    float attackMs = 5.0f;
    float decayMs = 120.0f;
    float sustain = 1.0f;    // [0.0, 1.0]
    float releaseMs = 40.0f;
};

struct Chop
{
    uint32_t id = 0;
    int startSample = 0;
    int endSample = 0;
    int assignedNote = 36; // C2 default
    float gainDb = 0.0f;
    AdsrParams adsr;
    float pitchSemitones = 0.0f;
    bool reverse = false;
    ChopPlaybackBehavior playbackBehavior = ChopPlaybackBehavior::Trigger;
    ChopEndBehavior endBehavior = ChopEndBehavior::StopAtRegion;
    VoiceMode voiceMode = VoiceMode::Mono;
    std::optional<StretchSettings> stretchOverride;
};

enum class InputViewMode
{
    MidiPiano,
    Qwerty
};

struct InputViewConfig
{
    InputViewMode mode = InputViewMode::MidiPiano;
    int midiKeyCount = 25; // 25 | 49 | 61 | 88
    int baseOctave = 2;    // C2 for 25-key default
};

// Immutable snapshot published from message thread -> audio thread.
// Audio thread holds read-only std::shared_ptr<const AudioSnapshot>.
struct AudioSnapshot
{
    std::shared_ptr<const SampleAsset> sample;
    std::vector<Chop> chops;
    PlaybackMode playbackMode = PlaybackMode::Chop;
    uint32_t selectedChopId = 0;
    int keyboardRootNote = 36; // Matches active octave's bottom C (e.g., C2 = 36)
    bool velocitySensitive = true;
    ChopEndBehavior globalEndBehavior = ChopEndBehavior::StopAtRegion;
    DeclickMode declickMode = DeclickMode::Soft;
    StretchSettings globalStretch;
};
