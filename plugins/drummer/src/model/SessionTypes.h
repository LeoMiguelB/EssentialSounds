#pragma once

#include "model/SampleAsset.h"

#include <array>
#include <cstdint>
#include <memory>
#include <string>

enum class ChokeGroup : uint8_t
{
    None = 0,
    A    = 1,
    B    = 2
};

static constexpr int kNumDrumPads = 16;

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

struct AdsrParams
{
    float attackMs = 5.0f;
    float decayMs = 120.0f;
    float sustain = 1.0f;
    float releaseMs = 40.0f;
};

// Lightweight key-highlight proxy shared with MidiPianoView / QwertyKeyboardView
struct Chop
{
    uint32_t id = 0;
    int assignedNote = 36;
};

struct DrumPad
{
    int slotIndex = 0;        // 0..15 (4x4 grid)
    std::string name;
    std::string filePath;
    std::shared_ptr<const SampleAsset> asset;
    int assignedNote = 36;    // Default chromatic C2..D#3 (36..51)
    float gainDb = 0.0f;
    float pitchSemitones = 0.0f;
    AdsrParams adsr;
    bool reverse = false;
    ChopPlaybackBehavior playbackBehavior = ChopPlaybackBehavior::Trigger;
    bool muted = false;
    bool soloed = false;
    ChokeGroup chokeGroup = ChokeGroup::None;

    bool hasSample() const noexcept { return asset != nullptr && asset->numSamples() > 0; }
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
struct DrummerSnapshot
{
    std::array<DrumPad, kNumDrumPads> drumPads {};
    int selectedDrumPad = 0;
    bool anyDrumSoloed = false;
    bool velocitySensitive = true;
};
