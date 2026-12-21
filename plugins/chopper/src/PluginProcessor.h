#pragma once

#include "analysis/KeyDetector.h"
#include "analysis/SpectrumAnalyzer.h"
#include "audio/ReferenceSine.h"
#include "audio/VoiceEngine.h"
#include "dsp/stretch/SpectralStretchEngine.h"
#include "dsp/stretch/VarispeedEngine.h"
#include "io/AudioFileLoader.h"
#include "model/SampleAsset.h"
#include "model/SessionState.h"
#include "ui/HeaderBar.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>

class SamplingPluginAudioProcessor final : public juce::AudioProcessor
{
public:
    SamplingPluginAudioProcessor();
    ~SamplingPluginAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Sample loading & analysis (message thread)
    void loadSampleFile (const juce::File& file, bool preserveExistingChops = false);
    void loadDrumPadFile (int slotIndex, const juce::File& file);
    SessionState& getSessionState() noexcept { return sessionState; }
    const SessionState& getSessionState() const noexcept { return sessionState; }

    std::shared_ptr<const SampleAsset> getCurrentSample() const noexcept { return sessionState.getSample(); }
    std::shared_ptr<const SpectrumCache> getSpectrumCache() const noexcept { return spectrumCache; }
    HeaderBar::KeyStatus getKeyStatus() const noexcept { return keyStatus; }
    const juce::String& getDetectedKeyLabel() const noexcept { return detectedKeyLabel; }
    const juce::String& getLastLoadError() const noexcept { return lastLoadError; }

    // UI note injection (on-screen MIDI piano / QWERTY keyboard)
    void sendUiNoteOn (int midiNote, float velocity = 0.9f);
    void sendUiNoteOff (int midiNote);

    // Source transport playback (lock-free atomics for Play-and-Tap Live Slice)
    void setSourcePlaying (bool playing) noexcept;
    void setSourceLooping (bool looping) noexcept;
    void setSourcePlayheadSample (int samplePos) noexcept;
    void stopSourcePlayback() noexcept;
    bool isSourcePlaying() const noexcept { return sourcePlaying.load (std::memory_order_acquire); }
    bool isSourceLooping() const noexcept { return sourceLooping.load (std::memory_order_acquire); }
    int getSourcePlayheadSample() const noexcept { return sourcePlayheadSample.load (std::memory_order_acquire); }
    uint32_t getActiveChopId() const noexcept { return voiceEngine.getActiveChopId(); }
    int getActiveChopPlayhead() const noexcept { return voiceEngine.getActiveChopPlayhead(); }
    double getHostBpm() const noexcept { return hostBpm.load (std::memory_order_acquire); }

    // Hardware MIDI transport commands (CC / MMC SysEx) drained by UI timer
    static constexpr uint32_t kTransportPlay       = 1u << 0;
    static constexpr uint32_t kTransportStop       = 1u << 1;
    static constexpr uint32_t kTransportLoopToggle = 1u << 2;
    static constexpr uint32_t kTransportArmToggle  = 1u << 3;
    uint32_t consumePendingTransportCommands() noexcept
    {
        return pendingTransportCmd.exchange (0u, std::memory_order_acq_rel);
    }

    // Spectrum Inspector audition hook
    void setReferenceSine (float freqHz, bool active) noexcept;

    std::function<void()> onStateChanged;

private:
    void notifyStateChanged();
    void renderSourceTransport (juce::AudioBuffer<float>& buffer, const AudioSnapshot* snapshot) noexcept;

    AudioFileLoader fileLoader;
    ChromaKeyDetector keyDetector;
    SpectrumAnalyzer spectrumAnalyzer;

    SessionState sessionState;
    VoiceEngine voiceEngine;
    ReferenceSine referenceSine;
    VarispeedEngine globalVarispeed;
    SpectralStretchEngine globalSpectral;
    juce::MidiMessageCollector midiCollector;

    std::atomic<bool> sourcePlaying { false };
    std::atomic<bool> sourceLooping { false };
    std::atomic<int> sourcePlayheadSample { 0 };
    std::atomic<double> hostBpm { 0.0 };
    std::atomic<bool> stopAllVoicesRequested { false };
    std::atomic<uint32_t> pendingTransportCmd { 0u };
    double sourceReadPos = 0.0;
    double hostSampleRate = 44100.0;

    std::shared_ptr<const SpectrumCache> spectrumCache;
    HeaderBar::KeyStatus keyStatus = HeaderBar::KeyStatus::Idle;
    juce::String detectedKeyLabel;
    juce::String lastLoadError;
    uint64_t loadGeneration = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamplingPluginAudioProcessor)
};
