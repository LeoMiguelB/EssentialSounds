#pragma once

#include "dsp/stretch/TimeStretchEngine.h"

class VarispeedEngine final : public TimeStretchEngine
{
public:
    VarispeedEngine() = default;
    ~VarispeedEngine() override = default;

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
    static float hermite4 (float y0, float y1, float y2, float y3, float t) noexcept;

    double sampleRate_ = 44100.0;
    int maxChannels_ = 2;
    int maxBlockSize_ = 512;

    float ratio_ = 1.0f;
    float pitchSemitones_ = 0.0f; // Stored only; pitch follows ratio in Varispeed
    double phase_ = 0.0;
};
