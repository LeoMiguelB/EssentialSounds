#pragma once

class TimeStretchEngine
{
public:
    virtual ~TimeStretchEngine() = default;

    virtual void prepare (double sampleRate, int maxChannels, int maxBlockSize) = 0;
    virtual void reset() noexcept = 0;
    virtual void setRatio (float stretchRatio) noexcept = 0;         // 1.0 = original speed, 0.5 = half-speed
    virtual void setPitchSemitones (float semitones) noexcept = 0;   // ignored by Varispeed (pitch follows ratio)

    // Process input block into output block. Returns number of input samples consumed.
    virtual int process (const float* const* input,
                         int numInputSamples,
                         float* const* output,
                         int numOutputSamples,
                         int numChannels) noexcept = 0;
};
