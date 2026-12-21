#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace e1073
{
    constexpr double kPi = 3.14159265358979323846;

    inline constexpr std::array<float, 5> kHpfFreqsHz = { 0.0f, 50.0f, 80.0f, 160.0f, 300.0f };
    inline constexpr std::array<float, 5> kLowFreqsHz = { 0.0f, 35.0f, 60.0f, 110.0f, 220.0f };
    inline constexpr std::array<float, 7> kMidFreqsHz = { 0.0f, 360.0f, 700.0f, 1600.0f, 3200.0f, 4800.0f, 7200.0f };
    inline constexpr float kHighShelfFreqHz = 12000.0f;

    inline float dbToGain(float db) noexcept
    {
        return std::pow(10.0f, db * 0.05f);
    }

    inline float gainToDb(float g) noexcept
    {
        return 20.0f * std::log10(std::max(g, 1.0e-7f));
    }

    // Simple deterministic component tolerance offsets per channel
    struct ChannelDrift
    {
        float freqScale = 1.0f;    // +/- ~0.8% on filter corners
        float qScale    = 1.0f;    // +/- ~1.2% on Q
        float biasShift = 0.0f;    // subtle Class A asymmetry variance
        float satScale  = 1.0f;    // subtle transformer saturation knee variance

        static ChannelDrift forChannel(int ch, bool enabled) noexcept
        {
            if (!enabled || ch == 0)
                return {};
            // Deterministic right-channel vintage component mismatch
            if (ch == 1)
                return { 1.0085f, 0.987f, 0.008f, 1.035f };
            return { 0.994f, 1.011f, -0.006f, 0.975f };
        }
    };

    // Lightweight 1-pole DC blocker for asymmetric nonlinear stages
    struct DcBlocker
    {
        float x1 = 0.0f;
        float y1 = 0.0f;
        float r  = 0.995f;

        void prepare(double sampleRate, float cutoffHz = 8.0f) noexcept
        {
            r = std::exp(-static_cast<float>(2.0 * kPi * cutoffHz / sampleRate));
            reset();
        }

        void reset() noexcept
        {
            x1 = 0.0f;
            y1 = 0.0f;
        }

        inline float process(float x) noexcept
        {
            const float y = x - x1 + r * y1;
            x1 = x;
            y1 = y;
            return y;
        }
    };

    // Standard RBJ Audio EQ Cookbook biquad (Direct Form II Transposed)
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void reset() noexcept { z1 = z2 = 0.0f; }

        void setIdentity() noexcept
        {
            b0 = 1.0f; b1 = 0.0f; b2 = 0.0f;
            a1 = 0.0f; a2 = 0.0f;
        }

        void setLowShelf(double fs, double freqHz, double gainDb, double q) noexcept
        {
            freqHz = std::min(freqHz, fs * 0.45);
            const double A  = std::pow(10.0, gainDb / 40.0);
            const double w0 = 2.0 * kPi * freqHz / fs;
            const double cs = std::cos(w0);
            const double sn = std::sin(w0);
            const double alpha = sn / (2.0 * q);
            const double sqrtA2alpha = 2.0 * std::sqrt(A) * alpha;

            const double a0 = (A + 1.0) + (A - 1.0) * cs + sqrtA2alpha;
            b0 = static_cast<float>((A * ((A + 1.0) - (A - 1.0) * cs + sqrtA2alpha)) / a0);
            b1 = static_cast<float>((2.0 * A * ((A - 1.0) - (A + 1.0) * cs)) / a0);
            b2 = static_cast<float>((A * ((A + 1.0) - (A - 1.0) * cs - sqrtA2alpha)) / a0);
            a1 = static_cast<float>((-2.0 * ((A - 1.0) + (A + 1.0) * cs)) / a0);
            a2 = static_cast<float>(((A + 1.0) + (A - 1.0) * cs - sqrtA2alpha) / a0);
        }

        void setHighShelf(double fs, double freqHz, double gainDb, double q) noexcept
        {
            freqHz = std::min(freqHz, fs * 0.45);
            const double A  = std::pow(10.0, gainDb / 40.0);
            const double w0 = 2.0 * kPi * freqHz / fs;
            const double cs = std::cos(w0);
            const double sn = std::sin(w0);
            const double alpha = sn / (2.0 * q);
            const double sqrtA2alpha = 2.0 * std::sqrt(A) * alpha;

            const double a0 = (A + 1.0) - (A - 1.0) * cs + sqrtA2alpha;
            b0 = static_cast<float>((A * ((A + 1.0) + (A - 1.0) * cs + sqrtA2alpha)) / a0);
            b1 = static_cast<float>((-2.0 * A * ((A - 1.0) + (A + 1.0) * cs)) / a0);
            b2 = static_cast<float>((A * ((A + 1.0) + (A - 1.0) * cs - sqrtA2alpha)) / a0);
            a1 = static_cast<float>((2.0 * ((A - 1.0) - (A + 1.0) * cs)) / a0);
            a2 = static_cast<float>(((A + 1.0) - (A - 1.0) * cs - sqrtA2alpha) / a0);
        }

        void setPeaking(double fs, double freqHz, double gainDb, double q) noexcept
        {
            freqHz = std::min(freqHz, fs * 0.45);
            const double A  = std::pow(10.0, gainDb / 40.0);
            const double w0 = 2.0 * kPi * freqHz / fs;
            const double cs = std::cos(w0);
            const double sn = std::sin(w0);
            const double alpha = sn / (2.0 * q);

            const double a0 = 1.0 + alpha / A;
            b0 = static_cast<float>((1.0 + alpha * A) / a0);
            b1 = static_cast<float>((-2.0 * cs) / a0);
            b2 = static_cast<float>((1.0 - alpha * A) / a0);
            a1 = static_cast<float>((-2.0 * cs) / a0);
            a2 = static_cast<float>((1.0 - alpha / A) / a0);
        }

        void setHighPass2nd(double fs, double freqHz, double q) noexcept
        {
            freqHz = std::min(freqHz, fs * 0.45);
            const double w0 = 2.0 * kPi * freqHz / fs;
            const double cs = std::cos(w0);
            const double sn = std::sin(w0);
            const double alpha = sn / (2.0 * q);

            const double a0 = 1.0 + alpha;
            b0 = static_cast<float>(((1.0 + cs) * 0.5) / a0);
            b1 = static_cast<float>((-(1.0 + cs)) / a0);
            b2 = static_cast<float>(((1.0 + cs) * 0.5) / a0);
            a1 = static_cast<float>((-2.0 * cs) / a0);
            a2 = static_cast<float>((1.0 - alpha) / a0);
        }

        inline float process(float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    // 1st-order high-pass filter (used to build the 3rd-order 18 dB/oct B182 HPF)
    struct OnePoleHP
    {
        float a0 = 1.0f, b1 = 0.0f;
        float x1 = 0.0f, y1 = 0.0f;

        void reset() noexcept { x1 = y1 = 0.0f; }

        void setCutoff(double fs, double freqHz) noexcept
        {
            freqHz = std::min(freqHz, fs * 0.45);
            const float x = std::exp(-static_cast<float>(2.0 * kPi * freqHz / fs));
            a0 = 0.5f * (1.0f + x);
            b1 = x;
        }

        inline float process(float in) noexcept
        {
            const float out = a0 * (in - x1) + b1 * y1;
            x1 = in;
            y1 = out;
            return out;
        }
    };

    // 1st-order low-pass filter (used for secondary transformer damping & LF flux weighting)
    struct OnePoleLP
    {
        float a0 = 1.0f, b1 = 0.0f;
        float y1 = 0.0f;

        void reset() noexcept { y1 = 0.0f; }

        void setCutoff(double fs, double freqHz) noexcept
        {
            freqHz = std::min(freqHz, fs * 0.48);
            const float x = std::exp(-static_cast<float>(2.0 * kPi * freqHz / fs));
            a0 = 1.0f - x;
            b1 = x;
        }

        inline float process(float in) noexcept
        {
            y1 = a0 * in + b1 * y1;
            return y1;
        }
    };

    // Common snapshot of all runtime DSP parameters passed to E1073Engine
    struct EngineParams
    {
        bool  isMicMode    = false;   // false = Line (-10..+20 dB), true = Mic (+20..+80 dB)
        bool  lowImpedance = false;   // false = 1.2 kOhm, true = 300 Ohm (Mic mode tone flavor)
        bool  padEnabled   = false;   // -20 dB input attenuator
        bool  polarityInv  = false;   // 180 deg phase flip
        float gainDb       = 0.0f;    // Preamp stepped gain (Line: -10..+20, Mic: +20..+80)

        int   hpfIndex     = 0;       // 0=Off, 1=50, 2=80, 3=160, 4=300 Hz
        int   lowFreqIndex = 0;       // 0=Off, 1=35, 2=60, 3=110, 4=220 Hz
        float lowGainDb    = 0.0f;    // -16..+16 dB
        int   midFreqIndex = 0;       // 0=Off, 1=360, 2=700, 3=1600, 4=3200, 5=4800, 6=7200 Hz
        float midGainDb    = 0.0f;    // -18..+18 dB
        float highGainDb   = 0.0f;    // -16..+16 dB (fixed 12 kHz)
        bool  eqEnabled    = true;    // EQL toggle (EQ + HPF active)

        float outputDb     = 0.0f;    // -24..+12 dB output trim
        int   osIndex      = 1;       // 0=2x, 1=4x, 2=8x
        bool  driftEnabled = true;    // Subtle L/R vintage component mismatch
        bool  noiseEnabled = false;   // Optional subtle analog noise floor
        bool  bypass       = false;   // Clean global bypass
    };
}
