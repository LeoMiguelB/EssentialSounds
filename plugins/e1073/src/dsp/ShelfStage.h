#pragma once

#include "DspStage.h"
#include <algorithm>
#include <cmath>

namespace e1073
{
    // Models the B205 RC shelving networks:
    // - Low Shelf: Off / 35 / 60 / 110 / 220 Hz, +/-16 dB (broad ~6 dB/oct transition)
    // - High Shelf: fixed 12 kHz, +/-16 dB (wide slope reaching into 3-6 kHz)
    // Runs inside the oversampled domain so the 12 kHz shelf avoids Nyquist cramping.
    class ShelfStage
    {
    public:
        void prepare(double sampleRate) noexcept
        {
            fs = sampleRate;
            reset();
        }

        void reset() noexcept
        {
            lowShelf.reset();
            highShelf.reset();
            lastLowIdx = -1;
            lastLowGain = 999.0f;
            lastHighGain = 999.0f;
        }

        void update(int lowFreqIndex, float lowGainDb, float highGainDb, const ChannelDrift& drift) noexcept
        {
            const int clampedLow = std::clamp(lowFreqIndex, 0, static_cast<int>(kLowFreqsHz.size()) - 1);
            lowActive = (clampedLow != 0) && (std::abs(lowGainDb) > 0.02f);
            highActive = (std::abs(highGainDb) > 0.02f);

            if (lowActive && (clampedLow != lastLowIdx || std::abs(lowGainDb - lastLowGain) > 0.02f))
            {
                lastLowIdx = clampedLow;
                lastLowGain = lowGainDb;
                const double fc = static_cast<double>(kLowFreqsHz[static_cast<size_t>(clampedLow)]) * drift.freqScale;
                // Gentle analog RC transition slope
                const double q = 0.62 * drift.qScale;
                lowShelf.setLowShelf(fs, fc, lowGainDb, q);
            }
            else if (!lowActive)
            {
                lastLowIdx = clampedLow;
                lastLowGain = lowGainDb;
            }

            if (highActive && std::abs(highGainDb - lastHighGain) > 0.02f)
            {
                lastHighGain = highGainDb;
                const double fc = static_cast<double>(kHighShelfFreqHz) * drift.freqScale;
                // Slightly broader shelf matching the classic 1073 12 kHz voicing
                const double q = 0.56 * drift.qScale;
                highShelf.setHighShelf(fs, fc, highGainDb, q);
            }
            else if (!highActive)
            {
                lastHighGain = highGainDb;
            }
        }

        inline float processSample(float x) noexcept
        {
            float y = x;
            if (lowActive)
                y = lowShelf.process(y);
            if (highActive)
                y = highShelf.process(y);
            return y;
        }

    private:
        double fs = 48000.0;
        Biquad lowShelf;
        Biquad highShelf;
        bool lowActive = false;
        bool highActive = false;
        int lastLowIdx = -1;
        float lastLowGain = 999.0f;
        float lastHighGain = 999.0f;
    };
}
