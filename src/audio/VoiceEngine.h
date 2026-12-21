#pragma once

#include "dsp/stretch/SpectralStretchEngine.h"
#include "model/SessionTypes.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <cstdint>

class VoiceEngine
{
public:
    static constexpr int kMaxVoices = 8;

    void prepare (double sampleRate);
    void reset() noexcept;
    void stopAllVoices() noexcept;

    uint32_t getActiveChopId() const noexcept { return activeChopId.load (std::memory_order_acquire); }
    int getActiveChopPlayhead() const noexcept { return activeChopPlayhead.load (std::memory_order_acquire); }

    void handleMidi (const juce::MidiBuffer& midiMessages, const AudioSnapshot* snapshot) noexcept;
    void renderAdd (juce::AudioBuffer<float>& outputBuffer,
                    int startSample,
                    int numSamples,
                    const AudioSnapshot* snapshot) noexcept;

private:
    enum class EnvStage
    {
        Idle,
        Attack,
        Decay,
        Sustain,
        Release,
        FastFade // ~5 ms micro-fade on Mono voice stealing / Global Stop
    };

    struct Voice
    {
        bool active = false;
        uint32_t chopId = 0;
        int drumPadIndex = -1; // -1 = Sampler chop, 0..15 = Drum pad
        ChokeGroup chokeGroup = ChokeGroup::None;
        int midiNote = -1;
        uint64_t ageCounter = 0;

        double readPos = 0.0;
        double playbackRate = 1.0; // Used in Varispeed mode
        float stretchRatio = 1.0f; // Used in Spectral mode (length independent of pitch)
        float totalPitchSt = 0.0f;
        bool useSpectral = true;
        int startSample = 0;
        int endSample = 0;
        bool reverse = false;
        float gainLinear = 1.0f;
        ChopPlaybackBehavior behavior = ChopPlaybackBehavior::Trigger;

        EnvStage envStage = EnvStage::Idle;
        float envLevel = 0.0f;
        float attackInc = 1.0f;
        float decayDec = 0.0f;
        float sustainLevel = 1.0f;
        float releaseDec = 0.0f;
        float fastFadeDec = 0.0f;
    };

    void noteOn (int midiNote, float velocity, const AudioSnapshot& snapshot) noexcept;
    void noteOnDrum (int midiNote, float velocity, const AudioSnapshot& snapshot) noexcept;
    void noteOff (int midiNote) noexcept;
    void triggerVoice (Voice& v,
                       int voiceIndex,
                       const Chop& chop,
                       int midiNote,
                       float velocity,
                       float extraPitchSemitones,
                       const StretchSettings& stretch,
                       bool velocitySensitive,
                       ChopEndBehavior globalEndBehavior,
                       DeclickMode declickMode,
                       double sourceSampleRate,
                       int sourceLength) noexcept;
    void stealVoice (Voice& v) noexcept;
    int findFreeVoiceIndex() noexcept;
    float advanceEnvelope (Voice& v) noexcept;

    double hostSampleRate = 44100.0;
    uint64_t globalAge = 0;
    std::atomic<uint32_t> activeChopId { 0 };
    std::atomic<int> activeChopPlayhead { -1 };
    std::array<Voice, kMaxVoices> voices {};
    std::array<SpectralStretchEngine, kMaxVoices> stretchers {};

    // Pre-allocated scratch buffers for zero-allocation Spectral processing
    static constexpr int kScratchSize = 512;
    std::array<float, kScratchSize * 4> inScratchL {};
    std::array<float, kScratchSize * 4> inScratchR {};
    std::array<float, kScratchSize> outScratchL {};
    std::array<float, kScratchSize> outScratchR {};
};
