#pragma once

#include "DspStage.h"
#include <algorithm>
#include <cmath>

namespace e1073
{
    // Models the switched BA283 / BA284 Class A discrete 3-transistor preamp stages.
    // Key 1073 behavior: turning up the stepped red gain knob lowers negative feedback,
    // which raises gain AND brings out asymmetric even-order (2nd/4th) harmonic warmth.
    class PreampStage
    {
    public:
        void prepare(double sampleRate) noexcept
        {
            fs = sampleRate;
            dcBlock.prepare(fs, 8.0f);
            reset();
        }

        void reset() noexcept
        {
            dcBlock.reset();
            envState = 0.0f;
        }

        void update(bool isMicMode, float gainDb, const ChannelDrift& drift) noexcept
        {
            // Normalized feedback-reduction factor in [0, 1] as the rotary switch climbs.
            if (isMicMode)
            {
                // Keep Mic mode musically playable in a DAW without blasting +80 dB raw:
                // internal calibration offsets raw mic-level voltage by -35 dB while preserving drive.
                const float norm = std::clamp((gainDb - 20.0f) / 60.0f, 0.0f, 1.0f);
                linearGain = dbToGain((gainDb - 35.0f) * 0.55f);
                drive      = (0.75f + norm * 1.15f) * drift.satScale;
                asymmetry  = (0.09f + norm * 0.16f) + drift.biasShift;
                sagAmount  = 0.05f + norm * 0.09f;
            }
            else
            {
                // Line mode (-10..+20 dB): exact calibrated gain.
                const float norm = std::clamp((gainDb + 10.0f) / 30.0f, 0.0f, 1.0f);
                linearGain = dbToGain(gainDb);
                drive      = (0.48f + norm * 0.62f) * drift.satScale;
                asymmetry  = (0.055f + norm * 0.125f) + drift.biasShift;
                sagAmount  = 0.025f + norm * 0.055f;
            }
        }

        inline float processSample(float x) noexcept
        {
            const float driven = x * linearGain;

            // Subtle +24 V rail sag envelope so heavy transients breathe dynamically.
            const float mag = std::abs(driven);
            const float coeff = (mag > envState) ? 0.008f : 0.0005f;
            envState += coeff * (mag - envState);
            const float railScale = 1.0f / (1.0f + sagAmount * std::min(envState, 4.0f));

            // Single-ended Class A asymmetric transfer curve:
            // soft tanh envelope + warm even-order (2nd harmonic) transfer term.
            const float d = drive;
            const float a = asymmetry;
            const float u = driven * railScale;
            const float softPos = std::tanh(d * u) / d;
            const float evenTerm = a * softPos * softPos;
            const float out = softPos + evenTerm;
            return dcBlock.process(out);
        }

    private:
        double fs = 48000.0;
        DcBlocker dcBlock;
        float linearGain = 1.0f;
        float drive = 0.8f;
        float asymmetry = 0.04f;
        float sagAmount = 0.04f;
        float envState = 0.0f;
    };
}
