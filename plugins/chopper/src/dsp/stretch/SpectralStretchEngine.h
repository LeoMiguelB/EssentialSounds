#pragma once

#include "dsp/stretch/TimeStretchEngine.h"

#include "signalsmith-stretch/signalsmith-stretch.h"

#include <memory>

class SpectralStretchEngine final : public TimeStretchEngine
{
public:
    SpectralStretchEngine() = default;
    ~SpectralStretchEngine() override = default;

    void prepare (double sampleRate, int maxChannels, int maxBlockSize) override;
    void reset() noexcept override;
    void setRatio (float stretchRatio) noexcept override;
    void setPitchSemitones (float semitones) noexcept override;

    int process (const float* const* input,
                 int numInputSamples,
                 float* const* output,
                 int numOutputSamples,
                 int numChannels) noexcept override;

private:
    signalsmith::stretch::SignalsmithStretch<float> stretcher;
    double currentSampleRate = 44100.0;
    int configuredChannels = 2;
    float ratio = 1.0f;
    float pitchSemitones = 0.0f;
    double fracAccumulator = 0.0;
    bool prepared = false;
};
