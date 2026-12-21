#pragma once

#include "DspStage.h"
#include <algorithm>
#include <cmath>

namespace e1073
{
    // Models the BA283 single-ended Class A output driver feeding the gapped LO1166
    // DC-biased (~70 mA) iron output transformer.
    // Wave 1: continuous output trim + LF-weighted hysteresis memory + asymmetric peak rounding.
    // Wave 2 upgrade path: replace with full discretized Jiles-Atherton ferromagnetic hysteresis.
    class OutputIronStage
    {
    public:
        void prepare(double sampleRate) noexcept
        {
            fs = sampleRate;
            lfWeight.setCutoff(fs, 140.0);
            hfRoll.setCutoff(fs, 38000.0);
            dcBlock.prepare(fs, 6.0f);
            reset();
        }

        void reset() noexcept
        {
            lfWeight.reset();
            hfRoll.reset();
            dcBlock.reset();
            fluxMemory = 0.0f;
        }

        void update(float outputDb, const ChannelDrift& drift) noexcept
        {
            trimGain = dbToGain(outputDb);
            satDrive = 0.90f * drift.satScale;
            dcBias   = 0.032f + drift.biasShift; // subtle asymmetric LO1166 ~70 mA DC bias feel
        }

        inline float processSample(float x) noexcept
        {
            const float trimmed = x * trimGain;

            // Low frequencies generate higher magnetic flux density in the LO1166 core.
            const float low = lfWeight.process(trimmed);

            // Hysteresis state memory (B-H lag approximation applied to LF core flux,
            // leaving the upper-frequency transient path crisp and open).
            fluxMemory = 0.88f * fluxMemory + 0.12f * low;
            const float lfDrive = trimmed + 0.35f * fluxMemory;

            // Smooth asymmetric iron rounding without brick-wall harshness.
            const float d = satDrive;
            const float b = dcBias;
            const float iron = (std::tanh(d * (lfDrive + b)) - std::tanh(d * b)) / d;

            // Combine LF iron rounding with open full-band headroom.
            const float out = 0.55f * iron + 0.45f * trimmed;
            return dcBlock.process(hfRoll.process(out));
        }

    private:
        double fs = 48000.0;
        OnePoleLP lfWeight;
        OnePoleLP hfRoll;
        DcBlocker dcBlock;
        float fluxMemory = 0.0f;
        float trimGain = 1.0f;
        float satDrive = 0.90f;
        float dcBias = 0.032f;
    };
}
