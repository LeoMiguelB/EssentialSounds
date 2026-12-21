#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/E1073Engine.h"
#include "dsp/E1073Params.h"

class E1073AudioProcessor : public juce::AudioProcessor
{
public:
    E1073AudioProcessor();
    ~E1073AudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    float getMeterPeak() const noexcept { return engine.getMeterPeak(); }

private:
    e1073::EngineParams readParams() const noexcept;

    juce::AudioProcessorValueTreeState apvts;
    e1073::E1073Engine engine;
    int lastReportedLatency = -1;
    uint32_t telemetryCountdown = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(E1073AudioProcessor)
};
