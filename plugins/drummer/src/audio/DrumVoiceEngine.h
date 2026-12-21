#pragma once

#include "model/SessionTypes.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <cstdint>

class DrumVoiceEngine
{
public:
    static constexpr int kMaxVoices = 8;

    void prepare (double sampleRate);
    void reset() noexcept;
    void stopAllVoices() noexcept;

    void handleMidi (const juce::MidiBuffer& midiMessages, const DrummerSnapshot* snapshot) noexcept;
    void renderAdd (juce::AudioBuffer<float>& outputBuffer,
                    int startSample,
                    int numSamples,
                    const DrummerSnapshot* snapshot) noexcept;

private:
    enum class EnvStage
    {
        Idle,
        Attack,
        Decay,
        Sustain,
        Release,
        FastFade
    };

    struct Voice
    {
        bool active = false;
        int drumPadIndex = -1;
        ChokeGroup chokeGroup = ChokeGroup::None;
        int midiNote = -1;
        uint64_t ageCounter = 0;

        double readPos = 0.0;
        double playbackRate = 1.0;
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

    void noteOn (int midiNote, float velocity, const DrummerSnapshot& snapshot) noexcept;
    void noteOff (int midiNote) noexcept;
    void stealVoice (Voice& v) noexcept;
    int findFreeVoiceIndex() noexcept;
    float advanceEnvelope (Voice& v) noexcept;

    double hostSampleRate = 44100.0;
    uint64_t globalAge = 0;
    std::array<Voice, kMaxVoices> voices {};
};
