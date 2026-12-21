#pragma once

#include "DspStage.h"
#include <algorithm>

namespace e1073
{
    // Models the B182 3rd-order (18 dB/octave) minimum-phase high-pass filter.
    // Cascading a 1st-order RC stage with a slightly underdamped 2nd-order stage
    // creates the classic Neve low-end corner shoulder that pairs tightly with the 60 Hz shelf.
    class HighPassStage
    {
    public:
        void prepare(double sampleRate) noexcept
        {
            fs = sampleRate;
            reset();
        }

        void reset() noexcept
        {
            stage1.reset();
            stage2.reset();
            lastIndex = -1;
            lastFreqScale = -1.0f;
        }

        void update(int hpfIndex, const ChannelDrift& drift) noexcept
        {
            const int clamped = std::clamp(hpfIndex, 0, static_cast<int>(kHpfFreqsHz.size()) - 1);
            active = (clamped != 0);
            if (!active)
            {
                lastIndex = 0;
                return;
            }
            if (clamped != lastIndex || std::abs(drift.freqScale - lastFreqScale) > 1.0e-5f)
            {
                lastIndex = clamped;
                lastFreqScale = drift.freqScale;
                const double fc = static_cast<double>(kHpfFreqsHz[static_cast<size_t>(clamped)]) * drift.freqScale;
                stage1.setCutoff(fs, fc);
                stage2.setHighPass2nd(fs, fc, 0.92 * drift.qScale);
            }
        }

        inline float processSample(float x) noexcept
        {
            if (!active)
                return x;
            return stage2.process(stage1.process(x));
        }

    private:
        double fs = 48000.0;
        OnePoleHP stage1;
        Biquad stage2;
        bool active = false;
        int lastIndex = -1;
        float lastFreqScale = -1.0f;
    };
}
