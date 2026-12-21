#pragma once

#include "DspStage.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace e1073
{
    namespace paramId
    {
        inline constexpr const char* micMode      = "mic_mode";
        inline constexpr const char* lowImpedance = "low_impedance";
        inline constexpr const char* pad          = "pad";
        inline constexpr const char* polarity     = "polarity";
        inline constexpr const char* lineGain     = "line_gain";     // -10..+20 dB (5 dB steps)
        inline constexpr const char* micGain      = "mic_gain";      // +20..+80 dB (5 dB steps)

        inline constexpr const char* hpfFreq      = "hpf_freq";      // Off/50/80/160/300
        inline constexpr const char* lowFreq      = "low_freq";      // Off/35/60/110/220
        inline constexpr const char* lowGain      = "low_gain";      // -16..+16 dB
        inline constexpr const char* midFreq      = "mid_freq";      // Off/360/700/1.6k/3.2k/4.8k/7.2k
        inline constexpr const char* midGain      = "mid_gain";      // -18..+18 dB
        inline constexpr const char* highGain     = "high_gain";     // -16..+16 dB (fixed 12 kHz)
        inline constexpr const char* eqEnabled    = "eq_enabled";

        inline constexpr const char* outputDb     = "output_db";     // -24..+12 dB
        inline constexpr const char* oversampling = "oversampling";  // 2x / 4x / 8x
        inline constexpr const char* drift        = "drift";
        inline constexpr const char* noise        = "noise";
        inline constexpr const char* bypass       = "bypass";
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ paramId::micMode, 1 }, "Mic Mode", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ paramId::lowImpedance, 1 }, "300 Ohm Impedance", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ paramId::pad, 1 }, "Pad (-20 dB)", false));
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ paramId::polarity, 1 }, "Polarity Invert", false));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ paramId::lineGain, 1 }, "Line Gain",
            juce::NormalisableRange<float>(-10.0f, 20.0f, 5.0f), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ paramId::micGain, 1 }, "Mic Gain",
            juce::NormalisableRange<float>(20.0f, 80.0f, 5.0f), 30.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ paramId::hpfFreq, 1 }, "HPF Frequency",
            juce::StringArray{ "OFF", "50 Hz", "80 Hz", "160 Hz", "300 Hz" }, 0));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ paramId::lowFreq, 1 }, "Low Shelf Freq",
            juce::StringArray{ "OFF", "35 Hz", "60 Hz", "110 Hz", "220 Hz" }, 2));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ paramId::lowGain, 1 }, "Low Shelf Gain",
            juce::NormalisableRange<float>(-16.0f, 16.0f, 0.1f), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ paramId::midFreq, 1 }, "Mid Bell Freq",
            juce::StringArray{ "OFF", "360 Hz", "700 Hz", "1.6 kHz", "3.2 kHz", "4.8 kHz", "7.2 kHz" }, 5));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ paramId::midGain, 1 }, "Mid Bell Gain",
            juce::NormalisableRange<float>(-18.0f, 18.0f, 0.1f), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ paramId::highGain, 1 }, "High Shelf Gain",
            juce::NormalisableRange<float>(-16.0f, 16.0f, 0.1f), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ paramId::eqEnabled, 1 }, "EQ Active", true));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ paramId::outputDb, 1 }, "Output Level",
            juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ paramId::oversampling, 1 }, "Oversampling",
            juce::StringArray{ "2x", "4x", "8x" }, 1));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ paramId::drift, 1 }, "Analog Drift", true));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ paramId::noise, 1 }, "Noise Floor", false));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ paramId::bypass, 1 }, "Bypass", false));

        return { params.begin(), params.end() };
    }
}
