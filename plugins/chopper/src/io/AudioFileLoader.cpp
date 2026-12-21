#include "io/AudioFileLoader.h"
#include "util/DiagnosticsLog.h"

#include <limits>
#include <utility>

namespace
{
bool readAllChunks (juce::AudioFormatReader& reader, juce::AudioBuffer<float>& dest, int totalSamples, bool stereo)
{
    constexpr int kChunk = 65536;
    int pos = 0;
    int okChunks = 0;

    while (pos < totalSamples)
    {
        const int count = juce::jmin (kChunk, totalSamples - pos);
        const bool ok = reader.read (&dest, pos, count, pos, true, stereo);
        if (ok)
        {
            ++okChunks;
            pos += count;
        }
        else
        {
            // MP3 readers often overestimate lengthInSamples slightly (ID3/Xing/LAME padding).
            // Keep audio if earlier chunks decoded cleanly; only fail if nothing decoded.
            break;
        }
    }

    if (okChunks > 0)
        return true;

    return dest.getMagnitude (0, totalSamples) > 0.0f;
}
} // namespace

AudioFileLoader::AudioFileLoader()
    : generation (std::make_shared<std::atomic<uint64_t>> (0)),
      alive (std::make_shared<std::atomic<bool>> (true))
{
    formatManager.registerBasicFormats();
}

AudioFileLoader::~AudioFileLoader()
{
    alive->store (false, std::memory_order_release);
    generation->fetch_add (1, std::memory_order_acq_rel);
    pool.removeAllJobs (true, 2000);
}

void AudioFileLoader::loadAsync (const juce::File& file, CompletionCallback onComplete)
{
    const auto requestGen = generation->fetch_add (1, std::memory_order_acq_rel) + 1;

    // Drop any queued job that has not started yet.
    pool.removeAllJobs (false, 0);

    std::weak_ptr<std::atomic<bool>> weakAlive = alive;
    std::weak_ptr<std::atomic<uint64_t>> weakGen = generation;

    auto postResult = [weakAlive, weakGen, requestGen, cb = std::move (onComplete)] (
                          std::shared_ptr<const SampleAsset> asset,
                          juce::String error) mutable
    {
        juce::MessageManager::callAsync (
            [weakAlive, weakGen, requestGen, cb = std::move (cb), asset = std::move (asset), error = std::move (error)]() mutable
            {
                auto aliveFlag = weakAlive.lock();
                auto genFlag = weakGen.lock();

                if (aliveFlag == nullptr || genFlag == nullptr)
                    return;

                if (! aliveFlag->load (std::memory_order_acquire))
                    return;

                if (genFlag->load (std::memory_order_acquire) != requestGen)
                    return;

                if (cb)
                    cb (std::move (asset), std::move (error));
            });
    };

    pool.addJob ([this, file, weakAlive, weakGen, requestGen, postResult = std::move (postResult)]() mutable
    {
        auto isStale = [&weakAlive, &weakGen, requestGen]() -> bool
        {
            auto aliveFlag = weakAlive.lock();
            auto genFlag = weakGen.lock();
            return aliveFlag == nullptr
                || genFlag == nullptr
                || ! aliveFlag->load (std::memory_order_acquire)
                || genFlag->load (std::memory_order_acquire) != requestGen;
        };

        if (isStale())
            return;

        if (! file.existsAsFile())
        {
            postResult (nullptr, "File does not exist.");
            return;
        }

        std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));

        if (isStale())
            return;

        if (reader == nullptr)
        {
            postResult (nullptr, "Unsupported or unreadable audio file.");
            return;
        }

        const auto numChannels = static_cast<int> (reader->numChannels);
        const auto lengthInSamples = reader->lengthInSamples;

        if (numChannels <= 0 || lengthInSamples <= 0)
        {
            postResult (nullptr, "Audio file contains no samples.");
            return;
        }

        if (lengthInSamples > static_cast<juce::int64> (std::numeric_limits<int>::max()))
        {
            postResult (nullptr, "Audio file is too large to load.");
            return;
        }

        if (reader->sampleRate <= 0.0)
        {
            postResult (nullptr, "Audio file has an invalid sample rate.");
            return;
        }

        auto asset = std::make_shared<SampleAsset>();
        asset->file = file;
        asset->displayName = file.getFileNameWithoutExtension();
        asset->sourceSampleRate = reader->sampleRate;
        asset->buffer.setSize (numChannels, static_cast<int> (lengthInSamples), false, true, true);

        const auto readOk = readAllChunks (*reader, asset->buffer, static_cast<int> (lengthInSamples), numChannels > 1);

        if (isStale())
            return;

        if (! readOk)
        {
            DiagnosticsLog::instance().log (LogCategory::ChopState,
                "Decode failed: " + file.getFullPathName()
                + " | format=" + reader->getFormatName()
                + " | len=" + juce::String (lengthInSamples)
                + " | ch=" + juce::String (numChannels));
            postResult (nullptr, "Failed to decode audio file.");
            return;
        }

        postResult (std::move (asset), {});
    });
}

void AudioFileLoader::loadIndependentAsync (const juce::File& file, CompletionCallback onComplete)
{
    std::weak_ptr<std::atomic<bool>> weakAlive = alive;

    auto postResult = [weakAlive, cb = std::move (onComplete)] (
                          std::shared_ptr<const SampleAsset> asset,
                          juce::String error) mutable
    {
        juce::MessageManager::callAsync (
            [weakAlive, cb = std::move (cb), asset = std::move (asset), error = std::move (error)]() mutable
            {
                auto aliveFlag = weakAlive.lock();
                if (aliveFlag == nullptr || ! aliveFlag->load (std::memory_order_acquire))
                    return;

                if (cb)
                    cb (std::move (asset), std::move (error));
            });
    };

    pool.addJob ([this, file, weakAlive, postResult = std::move (postResult)]() mutable
    {
        auto isAlive = [&weakAlive]() -> bool
        {
            auto aliveFlag = weakAlive.lock();
            return aliveFlag != nullptr && aliveFlag->load (std::memory_order_acquire);
        };

        if (! isAlive())
            return;

        if (! file.existsAsFile())
        {
            postResult (nullptr, "File does not exist.");
            return;
        }

        std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
        if (! isAlive())
            return;

        if (reader == nullptr)
        {
            postResult (nullptr, "Unsupported or unreadable audio file.");
            return;
        }

        const auto numChannels = static_cast<int> (reader->numChannels);
        const auto lengthInSamples = reader->lengthInSamples;

        if (numChannels <= 0 || lengthInSamples <= 0 || reader->sampleRate <= 0.0
            || lengthInSamples > static_cast<juce::int64> (std::numeric_limits<int>::max()))
        {
            postResult (nullptr, "Invalid audio file.");
            return;
        }

        auto asset = std::make_shared<SampleAsset>();
        asset->file = file;
        asset->displayName = file.getFileNameWithoutExtension();
        asset->sourceSampleRate = reader->sampleRate;
        asset->buffer.setSize (numChannels, static_cast<int> (lengthInSamples), false, true, true);

        const auto readOk = readAllChunks (*reader, asset->buffer, static_cast<int> (lengthInSamples), numChannels > 1);

        if (! isAlive())
            return;

        if (! readOk)
        {
            DiagnosticsLog::instance().log (LogCategory::ChopState,
                "Decode failed: " + file.getFullPathName()
                + " | format=" + reader->getFormatName()
                + " | len=" + juce::String (lengthInSamples)
                + " | ch=" + juce::String (numChannels));
            postResult (nullptr, "Failed to decode audio file.");
            return;
        }

        postResult (std::move (asset), {});
    });
}
