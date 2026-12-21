#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

struct SampleAsset
{
    juce::AudioBuffer<float> buffer;
    double sourceSampleRate = 44100.0;
    juce::File file;
    juce::String displayName;

    int numChannels() const noexcept { return buffer.getNumChannels(); }
    int numSamples() const noexcept  { return buffer.getNumSamples(); }

    double durationSeconds() const noexcept
    {
        return (sourceSampleRate > 0.0)
                   ? static_cast<double> (buffer.getNumSamples()) / sourceSampleRate
                   : 0.0;
    }
};
