#pragma once

#include "audio/DrumVoiceEngine.h"
#include "io/AudioFileLoader.h"
#include "model/DrummerState.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <functional>

class DrummerAudioProcessor final : public juce::AudioProcessor
{
public:
    DrummerAudioProcessor();
    ~DrummerAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void loadDrumPadFile (int slotIndex, const juce::File& file);
    DrummerState& getState() noexcept { return state; }
    const DrummerState& getState() const noexcept { return state; }
    const juce::String& getLastLoadError() const noexcept { return lastLoadError; }

    void sendUiNoteOn (int midiNote, float velocity = 0.9f);
    void sendUiNoteOff (int midiNote);
    void stopAllVoices() noexcept;

    std::function<void()> onStateChanged;

private:
    void notifyStateChanged();

    AudioFileLoader fileLoader;
    DrummerState state;
    DrumVoiceEngine voiceEngine;
    juce::MidiMessageCollector midiCollector;
    std::atomic<bool> stopAllRequested { false };
    juce::String lastLoadError;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrummerAudioProcessor)
};
