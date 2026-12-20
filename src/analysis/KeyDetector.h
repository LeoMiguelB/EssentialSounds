#pragma once

#include "model/SampleAsset.h"

#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>

struct KeyDetectionResult
{
    juce::String keyLabel;   // e.g. "C", "Fm", "Ab", "C#m"
    float confidence = 0.0f; // Pearson correlation in [-1, 1]
    bool isValid = false;
};

class KeyDetector
{
public:
    using CompletionCallback = std::function<void (uint64_t generation, KeyDetectionResult result)>;

    virtual ~KeyDetector() = default;

    virtual void analyzeAsync (std::shared_ptr<const SampleAsset> asset,
                               uint64_t generation,
                               CompletionCallback onComplete) = 0;

    virtual void cancelAll() = 0;
};

class ChromaKeyDetector final : public KeyDetector
{
public:
    ChromaKeyDetector();
    ~ChromaKeyDetector() override;

    void analyzeAsync (std::shared_ptr<const SampleAsset> asset,
                       uint64_t generation,
                       CompletionCallback onComplete) override;

    void cancelAll() override;

    static KeyDetectionResult detectSynchronously (const SampleAsset& asset);

private:
    juce::ThreadPool pool { 1 };
    std::shared_ptr<std::atomic<uint64_t>> latestGeneration;
    std::shared_ptr<std::atomic<bool>> alive;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChromaKeyDetector)
};
