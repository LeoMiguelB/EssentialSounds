#pragma once

#include "model/SampleAsset.h"

#include <juce_core/juce_core.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

enum class SpectrumRangePreset
{
    Bass, // 20 – 250 Hz
    Mid,  // 150 – 1200 Hz
    Top,  // 800 – 6000 Hz
    Full  // 20 – 12000 Hz
};

struct SpectrumRangeBounds
{
    float minHz = 20.0f;
    float maxHz = 250.0f;
};

struct NoteGuidePoint
{
    int column = 0;
    float freqHz = 0.0f;
    int midiNote = 0;
    float strength = 0.0f; // [0, 1]
};

struct PitchReadout
{
    juce::String noteName; // e.g. "F1"
    float freqHz = 0.0f;
    int centsOffset = 0;   // [-50, +50]
};

struct SpectrumCache
{
    static constexpr float kGlobalMinHz = 20.0f;
    static constexpr float kGlobalMaxHz = 12000.0f;
    static constexpr int kLogRows = 512;

    int numColumns = 0;
    double durationSeconds = 0.0;
    // Row-major [row * numColumns + col], row 0 = kGlobalMinHz, row kLogRows-1 = kGlobalMaxHz
    // Values normalized in [0.0, 1.0] corresponding to [-84 dB, 0 dB]
    std::vector<float> magnitudes;
    // Recall-biased Layer 1+2 peak/sustain candidates across the full spectrum
    std::vector<NoteGuidePoint> noteGuide;

    static SpectrumRangeBounds getPresetBounds (SpectrumRangePreset preset) noexcept;
    static float rowToFreqHz (float normalizedRow) noexcept;       // [0, 1] -> Hz
    static float freqHzToRow (float freqHz) noexcept;              // Hz -> [0, 1]
    static PitchReadout freqHzToPitchReadout (float freqHz);
};

class SpectrumAnalyzer
{
public:
    using CompletionCallback = std::function<void (uint64_t generation, std::shared_ptr<const SpectrumCache>)>;

    SpectrumAnalyzer();
    ~SpectrumAnalyzer();

    void analyzeAsync (std::shared_ptr<const SampleAsset> asset,
                       uint64_t generation,
                       CompletionCallback onComplete);

    void cancelAll();

    static std::shared_ptr<const SpectrumCache> computeSynchronously (const SampleAsset& asset);

private:
    juce::ThreadPool pool { 1 };
    std::shared_ptr<std::atomic<uint64_t>> latestGeneration;
    std::shared_ptr<std::atomic<bool>> alive;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectrumAnalyzer)
};
