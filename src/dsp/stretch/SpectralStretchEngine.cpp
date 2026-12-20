#include "dsp/stretch/SpectralStretchEngine.h"

#include <algorithm>

void SpectralStretchEngine::prepare (double sampleRate, int maxChannels, int /*maxBlockSize*/)
{
    currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
    configuredChannels = std::max (1, maxChannels);

    stretcher.presetDefault (configuredChannels, static_cast<float> (currentSampleRate));
    stretcher.setTransposeSemitones (pitchSemitones);
    stretcher.reset();

    fracAccumulator = 0.0;
    prepared = true;
}

void SpectralStretchEngine::reset() noexcept
{
    if (prepared)
        stretcher.reset();
    fracAccumulator = 0.0;
}

void SpectralStretchEngine::setRatio (float stretchRatio) noexcept
{
    ratio = std::clamp (stretchRatio, 0.25f, 4.0f);
}

void SpectralStretchEngine::setPitchSemitones (float semitones) noexcept
{
    pitchSemitones = std::clamp (semitones, -24.0f, 24.0f);
    if (prepared)
        stretcher.setTransposeSemitones (pitchSemitones);
}

int SpectralStretchEngine::process (const float* const* input,
                                    int numInputSamples,
                                    float* const* output,
                                    int numOutputSamples,
                                    int numChannels) noexcept
{
    if (! prepared || numOutputSamples <= 0 || numChannels <= 0 || output == nullptr)
        return 0;

    if (numInputSamples <= 0 || input == nullptr)
    {
        for (int ch = 0; ch < numChannels; ++ch)
            std::fill_n (output[ch], numOutputSamples, 0.0f);
        return 0;
    }

    // Track fractional input consumption so extreme stretches (e.g. 0.25x smear) stay smooth.
    const double desiredIn = static_cast<double> (numOutputSamples) * static_cast<double> (ratio) + fracAccumulator;
    int consume = static_cast<int> (desiredIn);
    fracAccumulator = desiredIn - static_cast<double> (consume);
    consume = std::clamp (consume, 0, numInputSamples);

    stretcher.process (input, consume, output, numOutputSamples);
    return consume;
}
