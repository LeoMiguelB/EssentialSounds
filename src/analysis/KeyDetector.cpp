#include "analysis/KeyDetector.h"

#include <array>
#include <cmath>
#include <vector>

namespace
{
constexpr int kFftOrder = 12; // 4096 samples
constexpr int kFftSize  = 1 << kFftOrder;
constexpr int kHopSize  = kFftSize / 2;

constexpr double kMinFreqHz = 55.0;   // A1
constexpr double kMaxFreqHz = 2093.0; // C7

constexpr std::array<const char*, 12> kPitchClassNames {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

// Krumhansl-Kessler / Krumhansl-Schmuckler tonal hierarchy profiles
constexpr std::array<double, 12> kMajorProfile {
    6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88
};

constexpr std::array<double, 12> kMinorProfile {
    6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17
};

double pearsonCorrelation (const std::array<double, 12>& chroma,
                           const std::array<double, 12>& profile,
                           int rotation) noexcept
{
    double meanX = 0.0;
    double meanY = 0.0;
    for (int i = 0; i < 12; ++i)
    {
        meanX += chroma[(i + rotation) % 12];
        meanY += profile[i];
    }
    meanX /= 12.0;
    meanY /= 12.0;

    double num = 0.0;
    double denX = 0.0;
    double denY = 0.0;
    for (int i = 0; i < 12; ++i)
    {
        const double dx = chroma[(i + rotation) % 12] - meanX;
        const double dy = profile[i] - meanY;
        num += dx * dy;
        denX += dx * dx;
        denY += dy * dy;
    }

    const double denom = std::sqrt (denX * denY);
    return (denom > 1e-12) ? (num / denom) : 0.0;
}
} // namespace

ChromaKeyDetector::ChromaKeyDetector()
    : latestGeneration (std::make_shared<std::atomic<uint64_t>> (0)),
      alive (std::make_shared<std::atomic<bool>> (true))
{
}

ChromaKeyDetector::~ChromaKeyDetector()
{
    alive->store (false, std::memory_order_release);
    latestGeneration->fetch_add (1, std::memory_order_acq_rel);
    pool.removeAllJobs (true, 2000);
}

void ChromaKeyDetector::cancelAll()
{
    latestGeneration->fetch_add (1, std::memory_order_acq_rel);
    pool.removeAllJobs (false, 0);
}

void ChromaKeyDetector::analyzeAsync (std::shared_ptr<const SampleAsset> asset,
                                      uint64_t generation,
                                      CompletionCallback onComplete)
{
    if (asset == nullptr || asset->numSamples() <= 0 || asset->sourceSampleRate <= 0.0)
    {
        if (onComplete)
        {
            juce::MessageManager::callAsync ([cb = std::move (onComplete), generation]() mutable
            {
                cb (generation, {});
            });
        }
        return;
    }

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

        auto result = detectSynchronously (*asset);

        if (isStale())
            return;

        juce::MessageManager::callAsync (
            [weakAlive, weakGen, generation, cb = std::move (cb), result = std::move (result)]() mutable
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
                    cb (generation, std::move (result));
            });
    });
}

KeyDetectionResult ChromaKeyDetector::detectSynchronously (const SampleAsset& asset)
{
    const int numSamples = asset.numSamples();
    const int numChannels = asset.numChannels();
    const double sampleRate = asset.sourceSampleRate;

    if (numSamples < 64 || numChannels <= 0 || sampleRate <= 0.0)
        return {};

    // Downmix to mono (cap analysis at ~60s for snappy response on long files)
    const int maxSamples = juce::jmin (numSamples, static_cast<int> (sampleRate * 60.0));
    std::vector<float> mono (static_cast<size_t> (maxSamples), 0.0f);
    const float channelScale = 1.0f / static_cast<float> (numChannels);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* src = asset.buffer.getReadPointer (ch);
        for (int i = 0; i < maxSamples; ++i)
            mono[static_cast<size_t> (i)] += src[i] * channelScale;
    }

    juce::dsp::FFT fft (kFftOrder);
    juce::dsp::WindowingFunction<float> window (kFftSize, juce::dsp::WindowingFunction<float>::hann);
    std::vector<float> fftData (static_cast<size_t> (kFftSize * 2), 0.0f);

    std::array<double, 12> chroma {};
    const double binWidthHz = sampleRate / static_cast<double> (kFftSize);
    const int minBin = juce::jmax (1, static_cast<int> (std::ceil (kMinFreqHz / binWidthHz)));
    const int maxBin = juce::jmin (kFftSize / 2 - 1, static_cast<int> (std::floor (kMaxFreqHz / binWidthHz)));

    int framesProcessed = 0;
    for (int pos = 0; pos + kFftSize <= maxSamples || framesProcessed == 0; pos += kHopSize)
    {
        std::fill (fftData.begin(), fftData.end(), 0.0f);
        const int copyLen = juce::jmin (kFftSize, maxSamples - pos);
        if (copyLen <= 0)
            break;

        for (int i = 0; i < copyLen; ++i)
            fftData[static_cast<size_t> (i)] = mono[static_cast<size_t> (pos + i)];

        window.multiplyWithWindowingTable (fftData.data(), kFftSize);
        fft.performFrequencyOnlyForwardTransform (fftData.data());

        for (int bin = minBin; bin <= maxBin; ++bin)
        {
            const float mag = fftData[static_cast<size_t> (bin)];
            if (mag <= 1e-6f)
                continue;

            const double freq = static_cast<double> (bin) * binWidthHz;
            const double midiNote = 69.0 + 12.0 * std::log2 (freq / 440.0);
            const int pitchClass = ((static_cast<int> (std::llround (midiNote)) % 12) + 12) % 12;
            chroma[static_cast<size_t> (pitchClass)] += static_cast<double> (mag) * static_cast<double> (mag);
        }

        ++framesProcessed;
        if (pos + kFftSize >= maxSamples)
            break;
    }

    double totalEnergy = 0.0;
    for (double v : chroma)
        totalEnergy += v;

    if (totalEnergy <= 1e-12)
        return {};

    double bestScore = -2.0;
    int bestRoot = 0;
    bool bestIsMinor = false;

    for (int root = 0; root < 12; ++root)
    {
        const double majorScore = pearsonCorrelation (chroma, kMajorProfile, root);
        if (majorScore > bestScore)
        {
            bestScore = majorScore;
            bestRoot = root;
            bestIsMinor = false;
        }

        const double minorScore = pearsonCorrelation (chroma, kMinorProfile, root);
        if (minorScore > bestScore)
        {
            bestScore = minorScore;
            bestRoot = root;
            bestIsMinor = true;
        }
    }

    KeyDetectionResult result;
    result.keyLabel = juce::String (kPitchClassNames[static_cast<size_t> (bestRoot)]) + (bestIsMinor ? "m" : "");
    result.confidence = static_cast<float> (bestScore);
    result.isValid = true;
    return result;
}
