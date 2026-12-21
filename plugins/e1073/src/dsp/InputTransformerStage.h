#pragma once

#include "DspStage.h"
#include <algorithm>
#include <cmath>

namespace e1073
{
    // Models the balanced input transformer (Line 10 kOhm / Mic 1.2 kOhm / Mic 300 Ohm).
    // Wave 1: secondary-load HF damping + low-frequency-weighted soft magnetic saturation.
    // Wave 2 upgrade path: replace processSample() with a WDF coupled inductor + Jiles-Atherton core.
    class InputTransformerStage
    {
    public:
        void prepare(double sampleRate) noexcept
        {
            fs = sampleRate;
            lfSplit.setCutoff(fs, 160.0);
            hfDamp.setCutoff(fs, 42000.0);
            dcBlock.prepare(fs, 6.0f);
            reset();
        }

        void reset() noexcept
        {
            lfSplit.reset();
            hfDamp.reset();
            dcBlock.reset();
            fluxState = 0.0f;
            lastModeKey = -1;
        }

        void update(bool isMicMode, bool lowImpedance, const ChannelDrift& drift) noexcept
        {
            const int key = (isMicMode ? 2 : 0) + (lowImpedance ? 1 : 0);
            if (key != lastModeKey)
            {
                lastModeKey = key;
                // 300 Ohm loading damps the top end slightly more than 1.2 kOhm; Line stays very open.
                double cornerHz = 42000.0;
                if (isMicMode)
                    cornerHz = lowImpedance ? 18500.0 : 28000.0;
                hfDamp.setCutoff(fs, cornerHz * drift.freqScale);
            }
            driveScale = (isMicMode ? (lowImpedance ? 1.35f : 1.15f) : 0.72f) * drift.satScale;
            bias = (isMicMode ? 0.018f : 0.008f) + drift.biasShift * 0.5f;
        }

        inline float processSample(float x) noexcept
        {
            // LF-weighted magnetic flux: low frequencies drive the iron slightly harder.
            const float low = lfSplit.process(x);
            const float weighted = low * 1.35f;

            // Subtle hysteresis memory lag applied to the magnetic saturation modulation
            // (keeps the linear high-frequency path completely open and un-damped).
            fluxState = 0.85f * fluxState + 0.15f * weighted;

            const float d = driveScale;
            const float lowSat = (std::tanh(d * (weighted + bias + 0.25f * fluxState))
                                - std::tanh(d * bias)) / d;
            const float lowDelta = (lowSat - weighted) * 0.65f;

            // Apply gentle HF loading damping only from secondary termination (18.5-42 kHz).
            return hfDamp.process(dcBlock.process(x + lowDelta));
        }

    private:
        double fs = 48000.0;
        OnePoleLP lfSplit;
        OnePoleLP hfDamp;
        DcBlocker dcBlock;
        float fluxState = 0.0f;
        float driveScale = 0.72f;
        float bias = 0.008f;
        int lastModeKey = -1;
    };
}
