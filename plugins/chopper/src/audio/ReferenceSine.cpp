#include "ReferenceSine.h"

#include <algorithm>
#include <cmath>
#include <numbers>

void ReferenceSine::prepare (double sampleRate)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    phase = 0.0;
    currentGain = 0.0f;

    // One-pole smoothing coefficient for ~10 ms transition (reaches ~99% in ~4.6 * tau,
    // using tau = kRampTimeSeconds / 4.0 gives a snappy, click-free ~10 ms ramp).
    const double tauSamples = std::max (1.0, (kRampTimeSeconds * 0.25) * currentSampleRate);
    rampCoeff = static_cast<float> (1.0 - std::exp (-1.0 / tauSamples));
}

void ReferenceSine::setFrequency (float freqHz) noexcept
{
    const float clamped = std::clamp (freqHz, kMinFrequencyHz, kMaxFrequencyHz);
    targetFrequencyHz.store (clamped, std::memory_order_relaxed);
}

void ReferenceSine::setActive (bool isActive) noexcept
{
    active.store (isActive, std::memory_order_relaxed);
}

void ReferenceSine::setGainDb (float gainDb) noexcept
{
    const float linear = juce::Decibels::decibelsToGain (gainDb, -100.0f);
    targetGainLinear.store (linear, std::memory_order_relaxed);
}

void ReferenceSine::renderAdd (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) noexcept
{
    if (numSamples <= 0)
        return;

    const int numChannels = buffer.getNumChannels();
    if (numChannels <= 0)
        return;

    const bool isActive = active.load (std::memory_order_relaxed);
    const float goalGain = isActive ? targetGainLinear.load (std::memory_order_relaxed) : 0.0f;

    if (! isActive && currentGain <= kSilenceThreshold)
    {
        currentGain = 0.0f;
        return;
    }

    const float freqHz = targetFrequencyHz.load (std::memory_order_relaxed);
    constexpr double twoPi = 2.0 * std::numbers::pi_v<double>;
    const double phaseIncrement = twoPi * static_cast<double> (freqHz) / currentSampleRate;

    for (int i = 0; i < numSamples; ++i)
    {
        currentGain += rampCoeff * (goalGain - currentGain);

        const float sample = static_cast<float> (std::sin (phase)) * currentGain;
        const int writeIndex = startSample + i;

        for (int ch = 0; ch < numChannels; ++ch)
            buffer.addSample (ch, writeIndex, sample);

        phase += phaseIncrement;
        if (phase >= twoPi)
            phase -= twoPi;
    }

    if (! isActive && currentGain <= kSilenceThreshold)
        currentGain = 0.0f;
}
