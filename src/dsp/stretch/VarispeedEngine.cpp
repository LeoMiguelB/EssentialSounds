#include "dsp/stretch/VarispeedEngine.h"

#include <algorithm>
#include <cmath>

void VarispeedEngine::prepare (double sampleRate, int maxChannels, int maxBlockSize)
{
    sampleRate_ = sampleRate;
    maxChannels_ = maxChannels;
    maxBlockSize_ = maxBlockSize;
    reset();
}

void VarispeedEngine::reset() noexcept
{
    phase_ = 0.0;
}

void VarispeedEngine::setRatio (float stretchRatio) noexcept
{
    ratio_ = std::clamp (stretchRatio, 0.25f, 4.0f);
}

void VarispeedEngine::setPitchSemitones (float semitones) noexcept
{
    pitchSemitones_ = semitones;
}

float VarispeedEngine::hermite4 (float y0, float y1, float y2, float y3, float t) noexcept
{
    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * t + c2) * t + c1) * t + c0;
}

int VarispeedEngine::process (const float* const* input,
                              int numInputSamples,
                              float* const* output,
                              int numOutputSamples,
                              int numChannels) noexcept
{
    if (output == nullptr || numOutputSamples <= 0 || numChannels <= 0)
        return 0;

    if (input == nullptr || numInputSamples < 4)
    {
        for (int ch = 0; ch < numChannels; ++ch)
        {
            if (output[ch] != nullptr)
                std::fill_n (output[ch], numOutputSamples, 0.0f);
        }
        return 0;
    }

    const int maxIdx = numInputSamples - 1;
    const double step = static_cast<double> (ratio_);
    double pos = phase_;

    for (int n = 0; n < numOutputSamples; ++n)
    {
        if (pos >= static_cast<double> (numInputSamples))
        {
            for (int ch = 0; ch < numChannels; ++ch)
            {
                if (output[ch] != nullptr)
                    output[ch][n] = 0.0f;
            }
            continue;
        }

        const int i1 = std::clamp (static_cast<int> (std::floor (pos)), 0, maxIdx);
        const int i0 = std::max (0, i1 - 1);
        const int i2 = std::min (maxIdx, i1 + 1);
        const int i3 = std::min (maxIdx, i1 + 2);
        const float t = static_cast<float> (pos - static_cast<double> (i1));

        for (int ch = 0; ch < numChannels; ++ch)
        {
            if (output[ch] == nullptr)
                continue;

            const float* inCh = input[ch];
            if (inCh == nullptr)
            {
                output[ch][n] = 0.0f;
                continue;
            }

            output[ch][n] = hermite4 (inCh[i0], inCh[i1], inCh[i2], inCh[i3], t);
        }

        pos += step;
    }

    const int consumed = std::clamp (static_cast<int> (std::floor (pos)), 0, numInputSamples);
    phase_ = pos - static_cast<double> (consumed);
    if (phase_ < 0.0)
        phase_ = 0.0;

    return consumed;
}
