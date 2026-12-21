#include "analysis/SpectrumAnalyzer.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
constexpr int kFftOrder = 13; // 8192 samples (~5.4 Hz/bin @ 44.1 kHz)
constexpr int kFftSize  = 1 << kFftOrder;
constexpr int kMaxColumns = 1024;
constexpr float kFloorDb = -84.0f;

constexpr std::array<const char*, 12> kNoteNames {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};
} // namespace

SpectrumRangeBounds SpectrumCache::getPresetBounds (SpectrumRangePreset preset) noexcept
{
    switch (preset)
    {
        case SpectrumRangePreset::Bass: return { 20.0f, 250.0f };
        case SpectrumRangePreset::Mid:  return { 150.0f, 1200.0f };
        case SpectrumRangePreset::Top:  return { 800.0f, 6000.0f };
        case SpectrumRangePreset::Full: return { 20.0f, 12000.0f };
    }
    return { 20.0f, 250.0f };
}

float SpectrumCache::rowToFreqHz (float normalizedRow) noexcept
{
    const float t = juce::jlimit (0.0f, 1.0f, normalizedRow);
    return kGlobalMinHz * std::pow (kGlobalMaxHz / kGlobalMinHz, t);
}

float SpectrumCache::freqHzToRow (float freqHz) noexcept
{
    const float f = juce::jlimit (kGlobalMinHz, kGlobalMaxHz, freqHz);
    return std::log (f / kGlobalMinHz) / std::log (kGlobalMaxHz / kGlobalMinHz);
}

PitchReadout SpectrumCache::freqHzToPitchReadout (float freqHz)
{
    PitchReadout out;
    out.freqHz = juce::jlimit (kGlobalMinHz, kGlobalMaxHz, freqHz);

    const double midiFloat = 69.0 + 12.0 * std::log2 (static_cast<double> (out.freqHz) / 440.0);
    const int midiRounded = static_cast<int> (std::llround (midiFloat));
    const int cents = static_cast<int> (std::llround ((midiFloat - static_cast<double> (midiRounded)) * 100.0));
    const int pitchClass = ((midiRounded % 12) + 12) % 12;
    const int octave = (midiRounded / 12) - 1;

    out.noteName = juce::String (kNoteNames[static_cast<size_t> (pitchClass)]) + juce::String (octave);
    out.centsOffset = juce::jlimit (-50, 50, cents);
    return out;
}

SpectrumAnalyzer::SpectrumAnalyzer()
    : latestGeneration (std::make_shared<std::atomic<uint64_t>> (0)),
      alive (std::make_shared<std::atomic<bool>> (true))
{
}

SpectrumAnalyzer::~SpectrumAnalyzer()
{
    alive->store (false, std::memory_order_release);
    latestGeneration->fetch_add (1, std::memory_order_acq_rel);
    pool.removeAllJobs (true, 2000);
}

void SpectrumAnalyzer::cancelAll()
{
    latestGeneration->fetch_add (1, std::memory_order_acq_rel);
    pool.removeAllJobs (false, 0);
}

void SpectrumAnalyzer::analyzeAsync (std::shared_ptr<const SampleAsset> asset,
                                     uint64_t generation,
                                     CompletionCallback onComplete)
{
    if (asset == nullptr || asset->numSamples() <= 0 || asset->sourceSampleRate <= 0.0)
        return;

    latestGeneration->store (generation, std::memory_order_release);
    pool.removeAllJobs (false, 0);

    std::weak_ptr<std::atomic<bool>> weakAlive = alive;
    std::weak_ptr<std::atomic<uint64_t>> weakGen = latestGeneration;

    pool.addJob ([asset = std::move (asset), generation, weakAlive, weakGen, cb = std::move (onComplete)]() mutable
    {
        auto isStale = [&weakAlive, &weakGen, generation]() -> bool
        {
            auto aliveFlag = weakAlive.lock();
            auto genFlag = weakGen.lock();
            return aliveFlag == nullptr
                || genFlag == nullptr
                || ! aliveFlag->load (std::memory_order_acquire)
                || genFlag->load (std::memory_order_acquire) != generation;
        };

        if (isStale())
            return;

        auto cache = computeSynchronously (*asset);

        if (isStale())
            return;

        juce::MessageManager::callAsync (
            [weakAlive, weakGen, generation, cb = std::move (cb), cache = std::move (cache)]() mutable
            {
                auto aliveFlag = weakAlive.lock();
                auto genFlag = weakGen.lock();
                if (aliveFlag == nullptr || genFlag == nullptr)
                    return;
                if (! aliveFlag->load (std::memory_order_acquire))
                    return;
                if (genFlag->load (std::memory_order_acquire) != generation)
                    return;

                if (cb)
                    cb (generation, std::move (cache));
            });
    });
}

std::shared_ptr<const SpectrumCache> SpectrumAnalyzer::computeSynchronously (const SampleAsset& asset)
{
    const int numSamples = asset.numSamples();
    const int numChannels = asset.numChannels();
    const double sampleRate = asset.sourceSampleRate;

    if (numSamples < 64 || numChannels <= 0 || sampleRate <= 0.0)
        return {};

    // Downmix to mono
    std::vector<float> mono (static_cast<size_t> (numSamples), 0.0f);
    const float chScale = 1.0f / static_cast<float> (numChannels);
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* src = asset.buffer.getReadPointer (ch);
        for (int i = 0; i < numSamples; ++i)
            mono[static_cast<size_t> (i)] += src[i] * chScale;
    }

    const int hop = juce::jmax (kFftSize / 4, numSamples / kMaxColumns);
    const int numCols = juce::jlimit (1, kMaxColumns, (numSamples + hop - 1) / hop);

    auto cache = std::make_shared<SpectrumCache>();
    cache->numColumns = numCols;
    cache->durationSeconds = asset.durationSeconds();
    cache->magnitudes.assign (static_cast<size_t> (SpectrumCache::kLogRows) * static_cast<size_t> (numCols), 0.0f);

    juce::dsp::FFT fft (kFftOrder);
    juce::dsp::WindowingFunction<float> window (kFftSize, juce::dsp::WindowingFunction<float>::hann);
    std::vector<float> fftData (static_cast<size_t> (kFftSize * 2), 0.0f);

    const float binWidthHz = static_cast<float> (sampleRate / static_cast<double> (kFftSize));
    const int maxBin = kFftSize / 2 - 1;
    const float normFactor = 2.0f / static_cast<float> (kFftSize);

    // Precompute log-row -> FFT bin mapping for fast rendering
    std::array<float, SpectrumCache::kLogRows> rowBins {};
    for (int r = 0; r < SpectrumCache::kLogRows; ++r)
    {
        const float freq = SpectrumCache::rowToFreqHz (static_cast<float> (r) / static_cast<float> (SpectrumCache::kLogRows - 1));
        rowBins[static_cast<size_t> (r)] = freq / binWidthHz;
    }

    // Track per-column raw strongest peaks for recall-biased Note Guide (Layer 1)
    std::vector<std::vector<NoteGuidePoint>> rawColPeaks (static_cast<size_t> (numCols));

    for (int col = 0; col < numCols; ++col)
    {
        const int centerSample = juce::jmin (numSamples - 1, col * hop);
        const int startSample = centerSample - kFftSize / 2;

        std::fill (fftData.begin(), fftData.end(), 0.0f);
        for (int i = 0; i < kFftSize; ++i)
        {
            const int sIdx = startSample + i;
            if (sIdx >= 0 && sIdx < numSamples)
                fftData[static_cast<size_t> (i)] = mono[static_cast<size_t> (sIdx)];
        }

        window.multiplyWithWindowingTable (fftData.data(), kFftSize);
        fft.performFrequencyOnlyForwardTransform (fftData.data());

        // Map to log-frequency rows (linear interp between adjacent FFT bins)
        float colMax = 0.0f;
        for (int r = 0; r < SpectrumCache::kLogRows; ++r)
        {
            const float fBin = juce::jlimit (1.0f, static_cast<float> (maxBin - 1), rowBins[static_cast<size_t> (r)]);
            const int b0 = static_cast<int> (fBin);
            const float frac = fBin - static_cast<float> (b0);
            const float mag = (fftData[static_cast<size_t> (b0)] * (1.0f - frac)
                             + fftData[static_cast<size_t> (b0 + 1)] * frac) * normFactor;

            const float db = (mag > 1e-6f) ? (20.0f * std::log10 (mag)) : kFloorDb;
            const float normalized = juce::jlimit (0.0f, 1.0f, (db - kFloorDb) / (-kFloorDb));
            cache->magnitudes[static_cast<size_t> (r) * static_cast<size_t> (numCols) + static_cast<size_t> (col)] = normalized;
            colMax = juce::jmax (colMax, normalized);
        }

        // Layer 1: Collect strong local maxima (biased toward HIGH RECALL — low threshold)
        if (colMax > 0.28f)
        {
            const float peakThreshold = juce::jmax (0.28f, colMax * 0.62f);
            for (int r = 2; r < SpectrumCache::kLogRows - 2; ++r)
            {
                const float v = cache->magnitudes[static_cast<size_t> (r) * static_cast<size_t> (numCols) + static_cast<size_t> (col)];
                if (v < peakThreshold)
                    continue;

                const float vPrev = cache->magnitudes[static_cast<size_t> (r - 1) * static_cast<size_t> (numCols) + static_cast<size_t> (col)];
                const float vNext = cache->magnitudes[static_cast<size_t> (r + 1) * static_cast<size_t> (numCols) + static_cast<size_t> (col)];
                if (v >= vPrev && v >= vNext)
                {
                    const float freq = SpectrumCache::rowToFreqHz (static_cast<float> (r) / static_cast<float> (SpectrumCache::kLogRows - 1));
                    const int midi = static_cast<int> (std::llround (69.0 + 12.0 * std::log2 (static_cast<double> (freq) / 440.0)));
                    rawColPeaks[static_cast<size_t> (col)].push_back ({ col, freq, midi, v });
                }
            }
        }
    }

    // Layer 2: Light sustain check (keep any peak that either repeats in an adjacent column OR is very strong)
    for (int col = 0; col < numCols; ++col)
    {
        for (const auto& p : rawColPeaks[static_cast<size_t> (col)])
        {
            bool sustained = (p.strength > 0.72f);
            if (! sustained && col > 0)
            {
                for (const auto& prev : rawColPeaks[static_cast<size_t> (col - 1)])
                {
                    if (std::abs (prev.midiNote - p.midiNote) <= 0)
                    {
                        sustained = true;
                        break;
                    }
                }
            }
            if (! sustained && col + 1 < numCols)
            {
                for (const auto& next : rawColPeaks[static_cast<size_t> (col + 1)])
                {
                    if (std::abs (next.midiNote - p.midiNote) <= 0)
                    {
                        sustained = true;
                        break;
                    }
                }
            }

            if (sustained)
                cache->noteGuide.push_back (p);
        }
    }

    return cache;
}
