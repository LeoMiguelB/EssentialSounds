#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <atomic>

class ReferenceSine final
{
public:
    ReferenceSine() noexcept = default;

    void prepare (double sampleRate);

    void setFrequency (float freqHz) noexcept;
    void setActive (bool isActive) noexcept;
    void setGainDb (float gainDb) noexcept;

    void renderAdd (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) noexcept;

private:
    static constexpr float kMinFrequencyHz = 20.0f;
    static constexpr float kMaxFrequencyHz = 20000.0f;
    static constexpr float kDefaultFrequencyHz = 440.0f;
    static constexpr float kDefaultGainDb = -16.0f;
    static constexpr double kRampTimeSeconds = 0.010;
    static constexpr float kSilenceThreshold = 1.0e-6f;

    std::atomic<float> targetFrequencyHz { kDefaultFrequencyHz };
    std::atomic<float> targetGainLinear { 0.15848932f }; // -16.0 dB
    std::atomic<bool> active { false };

    double currentSampleRate { 44100.0 };
    double phase { 0.0 };
    float currentGain { 0.0f };
    float rampCoeff { 0.0f };
};
