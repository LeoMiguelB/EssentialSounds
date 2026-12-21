#include "dsp/E1073Engine.h"
#include <juce_core/juce_core.h>
#include <cmath>
#include <iostream>
#include <vector>

namespace
{
    int gFailures = 0;

    void check(bool cond, const char* msg)
    {
        if (!cond)
        {
            std::cerr << "[FAIL] " << msg << "\n";
            ++gFailures;
        }
        else
        {
            std::cout << "[PASS] " << msg << "\n";
        }
    }

    float measureSineRmsDb(e1073::E1073Engine& eng, const e1073::EngineParams& p,
                           double fs, float freqHz, float amp, int settleSamples = 4096, int measureSamples = 8192)
    {
        eng.prepare(fs, 512, 2);
        const int total = settleSamples + measureSamples;
        juce::AudioBuffer<float> buf(2, 512);
        double phase = 0.0;
        const double dPhase = 2.0 * e1073::kPi * freqHz / fs;
        double sumSq = 0.0;
        int counted = 0;

        for (int pos = 0; pos < total; pos += 512)
        {
            const int n = std::min(512, total - pos);
            buf.setSize(2, n, false, false, true);
            for (int i = 0; i < n; ++i)
            {
                const float s = amp * static_cast<float>(std::sin(phase));
                buf.setSample(0, i, s);
                buf.setSample(1, i, s);
                phase += dPhase;
            }
            eng.process(buf, p);
            for (int i = 0; i < n; ++i)
            {
                if (pos + i >= settleSamples)
                {
                    const float y = buf.getSample(0, i);
                    sumSq += static_cast<double>(y) * static_cast<double>(y);
                    ++counted;
                }
            }
        }
        const float rms = static_cast<float>(std::sqrt(sumSq / std::max(counted, 1)));
        return e1073::gainToDb(rms / (amp * 0.70710678f));
    }

    // Simple DFT magnitude at exact harmonic k * f0
    float measureHarmonicMag(const std::vector<float>& x, double fs, double f0, int k)
    {
        const double N = static_cast<double>(x.size());
        double re = 0.0, im = 0.0;
        for (size_t i = 0; i < x.size(); ++i)
        {
            const double w = 0.5 * (1.0 - std::cos(2.0 * e1073::kPi * static_cast<double>(i) / (N - 1.0)));
            const double ang = 2.0 * e1073::kPi * (k * f0) * static_cast<double>(i) / fs;
            re += static_cast<double>(x[i]) * w * std::cos(ang);
            im -= static_cast<double>(x[i]) * w * std::sin(ang);
        }
        return static_cast<float>(std::sqrt(re * re + im * im) * 2.0 / N);
    }

    void testBypassIsTransparent()
    {
        e1073::E1073Engine eng;
        eng.prepare(48000.0, 256, 2);
        e1073::EngineParams p;
        p.bypass = true;
        p.gainDb = 20.0f;
        p.lowGainDb = 16.0f;

        juce::AudioBuffer<float> buf(2, 256);
        for (int i = 0; i < 256; ++i)
            buf.setSample(0, i, 0.25f * std::sin(0.1f * i));
        auto copy = buf;
        eng.process(buf, p);

        float maxErr = 0.0f;
        for (int i = 0; i < 256; ++i)
            maxErr = std::max(maxErr, std::abs(buf.getSample(0, i) - copy.getSample(0, i)));
        check(maxErr < 1.0e-6f, "Bypass is sample-accurate transparent");
    }

    void testHighPassSlope()
    {
        e1073::E1073Engine eng;
        e1073::EngineParams p;
        p.driftEnabled = false;
        p.hpfIndex = 2; // 80 Hz @ 18 dB/oct
        const float gPass = measureSineRmsDb(eng, p, 48000.0, 1000.0f, 0.05f);
        const float gSub  = measureSineRmsDb(eng, p, 48000.0, 20.0f,   0.05f); // 2 octaves below 80 Hz
        const float drop = gPass - gSub;
        std::cout << "  HPF 80 Hz drop @ 20 Hz = " << drop << " dB\n";
        check(drop > 30.0f, "B182 3rd-order HPF attenuates 2 octaves below corner by > 30 dB");
    }

    void testResonantKickTrick()
    {
        // Classic study trick: 50 Hz HPF + 60 Hz Low Shelf boost (+10 dB)
        e1073::E1073Engine eng;
        e1073::EngineParams p;
        p.driftEnabled = false;
        p.hpfIndex = 1;     // 50 Hz
        p.lowFreqIndex = 2; // 60 Hz
        p.lowGainDb = 10.0f;

        const float g25  = measureSineRmsDb(eng, p, 48000.0, 25.0f,  0.04f);
        const float g70  = measureSineRmsDb(eng, p, 48000.0, 70.0f,  0.04f);
        const float g1k  = measureSineRmsDb(eng, p, 48000.0, 1000.0f, 0.04f);
        std::cout << "  50Hz HPF + 60Hz Shelf (+10 dB): 25Hz=" << g25 << " dB, 70Hz=" << g70 << " dB, 1kHz=" << g1k << " dB\n";
        check(g70 > g1k + 2.0f, "50 Hz HPF + 60 Hz Shelf boosts punch region above 1 kHz reference");
        check(g25 < g70 - 12.0f, "50 Hz HPF + 60 Hz Shelf sharply cuts sub-rumble below the bump");
    }

    void testMidProportionalQAndHighShelf()
    {
        e1073::E1073Engine eng;
        e1073::EngineParams p;
        p.driftEnabled = false;
        p.midFreqIndex = 5; // 4.8 kHz
        p.midGainDb = 12.0f;

        const float gCenter = measureSineRmsDb(eng, p, 48000.0, 4800.0f, 0.03f);
        const float gRef    = measureSineRmsDb(eng, p, 48000.0, 500.0f,  0.03f);
        std::cout << "  Mid Bell 4.8 kHz (+12 dB): center=" << gCenter << " dB, ref=" << gRef << " dB\n";
        check(gCenter - gRef > 8.0f, "B211 Mid Bell boosts 4.8 kHz presence strongly");

        e1073::EngineParams pHi;
        pHi.driftEnabled = false;
        pHi.highGainDb = 10.0f;
        const float g12k = measureSineRmsDb(eng, pHi, 48000.0, 12000.0f, 0.03f);
        const float g1k  = measureSineRmsDb(eng, pHi, 48000.0, 1000.0f,  0.03f);
        std::cout << "  High Shelf 12 kHz (+10 dB): 12kHz=" << g12k << " dB, 1kHz=" << g1k << " dB\n";
        check(g12k - g1k > 4.0f, "B205 12 kHz High Shelf lifts top end cleanly at 48 kHz");
    }

    void testClassAEvenHarmonics()
    {
        e1073::E1073Engine eng;
        constexpr double fs = 48000.0;
        eng.prepare(fs, 512, 2);

        e1073::EngineParams p;
        p.driftEnabled = false;
        p.gainDb = 15.0f; // driven Line mode
        p.osIndex = 1;    // 4x oversampling

        constexpr int settle = 2048;
        constexpr int capLen = 4096;
        std::vector<float> out;
        out.reserve(capLen);
        juce::AudioBuffer<float> buf(2, 512);
        const double f0 = 200.0;
        double ph = 0.0;

        for (int pos = 0; pos < settle + capLen; pos += 512)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float s = 0.18f * static_cast<float>(std::sin(ph));
                buf.setSample(0, i, s);
                buf.setSample(1, i, s);
                ph += 2.0 * e1073::kPi * f0 / fs;
            }
            eng.process(buf, p);
            for (int i = 0; i < 512; ++i)
                if (pos + i >= settle && static_cast<int>(out.size()) < capLen)
                    out.push_back(buf.getSample(0, i));
        }

        const float h1 = measureHarmonicMag(out, fs, f0, 1);
        const float h2 = measureHarmonicMag(out, fs, f0, 2);
        const float h3 = measureHarmonicMag(out, fs, f0, 3);
        std::cout << "  Class A Drive Harmonics: H2/H1=" << (h2 / h1) << ", H3/H1=" << (h3 / h1) << "\n";
        check(h2 > 1.0e-3f, "Class A preamp generates measurable even-order (2nd) harmonic warmth");
    }

    void testNoNaNsAcrossSampleRates()
    {
        for (double fs : { 44100.0, 48000.0, 96000.0 })
        {
            e1073::E1073Engine eng;
            eng.prepare(fs, 512, 2);
            e1073::EngineParams p;
            p.isMicMode = true;
            p.lowImpedance = true;
            p.gainDb = 75.0f;
            p.hpfIndex = 4;
            p.lowFreqIndex = 4;
            p.lowGainDb = 16.0f;
            p.midFreqIndex = 6;
            p.midGainDb = 18.0f;
            p.highGainDb = 16.0f;
            p.outputDb = 12.0f;
            p.noiseEnabled = true;

            juce::AudioBuffer<float> buf(2, 512);
            for (int i = 0; i < 512; ++i)
            {
                const float s = 0.8f * std::sin(0.05f * i);
                buf.setSample(0, i, s);
                buf.setSample(1, i, -s);
            }
            eng.process(buf, p);
            bool finite = true;
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 512; ++i)
                    if (!std::isfinite(buf.getSample(c, i)))
                        finite = false;
            check(finite, "Output remains finite (no NaN/Inf) under extreme settings");
        }
    }
}

int main()
{
    testBypassIsTransparent();
    testHighPassSlope();
    testResonantKickTrick();
    testMidProportionalQAndHighShelf();
    testClassAEvenHarmonics();
    testNoNaNsAcrossSampleRates();

    if (gFailures == 0)
    {
        std::cout << "\nALL E1073 TESTS PASSED!\n";
        return 0;
    }
    std::cerr << "\nE1073 TESTS FAILED: " << gFailures << " failure(s)\n";
    return 1;
}
