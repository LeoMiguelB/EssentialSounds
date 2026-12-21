#pragma once

#include "model/SampleAsset.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>

class AudioFileLoader
{
public:
    using CompletionCallback = std::function<void (std::shared_ptr<const SampleAsset>, juce::String error)>;

    AudioFileLoader();
    ~AudioFileLoader();

    void loadAsync (const juce::File& file, CompletionCallback onComplete);
    void loadIndependentAsync (const juce::File& file, CompletionCallback onComplete);

private:
    juce::AudioFormatManager formatManager;
    juce::ThreadPool pool { 1 };
    std::shared_ptr<std::atomic<uint64_t>> generation;
    std::shared_ptr<std::atomic<bool>> alive;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioFileLoader)
};
