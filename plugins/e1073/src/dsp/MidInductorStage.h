#pragma once

#include "DspStage.h"
#include <algorithm>
#include <cmath>

namespace e1073
{
    // Models the B211 tapped-inductor RLC mid presence band (single mid, classic 1073).
    // Wave 1: proportional/interactive Q (broad at small moves, tighter at +/-18 dB)
    // plus subtle inductive core saturation on the resonant difference component.
    // Wave 2 upgrade path: replace with chowdsp_wdf RLC network + nonlinear inductor core.
    class MidInductorStage
    {
    public:
        void prepare(double sampleRate) noexcept
        {
            fs = sampleRate;
            reset();
        }

        void reset() noexcept
        {
            bell.reset();
            lastFreqIdx = -1;
            lastGainDb = 999.0f;
        }

        void update(int midFreqIndex, float midGainDb, const ChannelDrift& drift) noexcept
        {
            const int clamped = std::clamp(midFreqIndex, 0, static_cast<int>(kMidFreqsHz.size()) - 1);
            active = (clamped != 0) && (std::abs(midGainDb) > 0.02f);
            if (!active)
            {
                lastFreqIdx = clamped;
                lastGainDb = midGainDb;
                return;
            }

            if (clamped != lastFreqIdx || std::abs(midGainDb - lastGainDb) > 0.02f)
            {
                lastFreqIdx = clamped;
                lastGainDb = midGainDb;
                const double fc = static_cast<double>(kMidFreqsHz[static_cast<size_t>(clamped)]) * drift.freqScale;

                // Interactive / proportional Q: gentle moves stay broad (0.65), heavy moves tighten (1.85).
                const double norm = std::clamp(std::abs(static_cast<double>(midGainDb)) / 18.0, 0.0, 1.0);
                const double q = (0.65 + norm * norm * 1.20) * drift.qScale;
                bell.setPeaking(fs, fc, midGainDb, q);
            }
            coreDrive = 0.25f * drift.satScale;
        }

        inline float processSample(float x) noexcept
        {
            if (!active)
                return x;

            const float eqOut = bell.process(x);
            // Subtle magnetic inductor saturation only on the added/subtracted mid energy.
            const float diff = eqOut - x;
            const float satDiff = std::tanh(diff * (1.0f + coreDrive)) / (1.0f + coreDrive);
            return x + (0.70f * diff + 0.30f * satDiff);
        }

    private:
        double fs = 48000.0;
        Biquad bell;
        bool active = false;
        float coreDrive = 0.25f;
        int lastFreqIdx = -1;
        float lastGainDb = 999.0f;
    };
}
