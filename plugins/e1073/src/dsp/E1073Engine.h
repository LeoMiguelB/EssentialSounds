#pragma once

#include "DspStage.h"
#include "InputTransformerStage.h"
#include "PreampStage.h"
#include "HighPassStage.h"
#include "ShelfStage.h"
#include "MidInductorStage.h"
#include "OutputIronStage.h"

#include <juce_dsp/juce_dsp.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <cmath>
#include <memory>

namespace e1073
{
    // Complete modular Neve 1073 DSP engine.
    // Signal flow mirrors the physical hardware:
    //   Oversample Up -> Input Xformer -> BA283/284 Preamp -> B182 HPF -> B205 Shelves
    //                 -> B211 Mid Inductor -> LO1166 Output Iron -> Oversample Down -> Polarity/Meter
    class E1073Engine
    {
    public:
        static constexpr int kMaxChannels = 2;

        void prepare(double sampleRate, int maxBlockSize, int numChannels)
        {
            baseSampleRate = sampleRate;
            channels = std::clamp(numChannels, 1, kMaxChannels);
            maxSamples = std::max(64, maxBlockSize);

            // Build 2x (order 1), 4x (order 2), and 8x (order 3) polyphase IIR oversamplers.
            for (size_t i = 0; i < oversamplers.size(); ++i)
            {
                const size_t factorOrder = i + 1; // 1=>2x, 2=>4x, 3=>8x
                oversamplers[i] = std::make_unique<juce::dsp::Oversampling<float>>(
                    static_cast<size_t>(channels),
                    factorOrder,
                    juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
                    true);
                oversamplers[i]->initProcessing(static_cast<size_t>(maxSamples));
            }

            prepareStagesForOs(currentOsIndex);
            reset();
        }

        void reset() noexcept
        {
            for (auto& os : oversamplers)
                if (os)
                    os->reset();

            for (auto& ch : chain)
            {
                ch.inXformer.reset();
                ch.preamp.reset();
                ch.hpf.reset();
                ch.shelves.reset();
                ch.mid.reset();
                ch.outIron.reset();
            }
            meterPeak.store(0.0f, std::memory_order_relaxed);
        }

        int getLatencySamples() const noexcept
        {
            const auto& os = oversamplers[static_cast<size_t>(currentOsIndex)];
            if (!os)
                return 0;
            return static_cast<int>(std::lround(os->getLatencyInSamples()));
        }

        float getMeterPeak() const noexcept
        {
            return meterPeak.load(std::memory_order_relaxed);
        }

        void process(juce::AudioBuffer<float>& buffer, const EngineParams& p) noexcept
        {
            if (p.bypass)
            {
                updateMeter(buffer);
                return;
            }

            const int requestedOs = std::clamp(p.osIndex, 0, 2);
            if (requestedOs != currentOsIndex)
            {
                currentOsIndex = requestedOs;
                prepareStagesForOs(currentOsIndex);
            }

            const int numCh = std::min(buffer.getNumChannels(), channels);
            const int totalSamples = buffer.getNumSamples();
            if (numCh <= 0 || totalSamples <= 0)
                return;

            // Optional pre-pad (-20 dB) before entering the input transformer.
            if (p.padEnabled)
                buffer.applyGain(dbToGain(-20.0f));

            // Subtle optional analog noise floor (quiet, slightly higher with more gain).
            if (p.noiseEnabled)
                addAnalogNoise(buffer, numCh, totalSamples, p.isMicMode, p.gainDb);

            auto& osPtr = oversamplers[static_cast<size_t>(currentOsIndex)];
            if (!osPtr)
            {
                updateMeter(buffer);
                return;
            }
            auto& os = *osPtr;

            // Process in safe chunks <= maxSamples so variable-block hosts (e.g. FL Studio) never overflow.
            for (int offset = 0; offset < totalSamples; offset += maxSamples)
            {
                const int chunkSamples = std::min(maxSamples, totalSamples - offset);
                float* ptrs[kMaxChannels] = {};
                for (int c = 0; c < numCh; ++c)
                    ptrs[c] = buffer.getWritePointer(c) + offset;

                juce::dsp::AudioBlock<float> block(ptrs,
                                                   static_cast<size_t>(numCh),
                                                   static_cast<size_t>(chunkSamples));
                auto osBlock = os.processSamplesUp(block);
                const size_t osSamples = osBlock.getNumSamples();

                for (int c = 0; c < numCh; ++c)
                {
                    const auto drift = ChannelDrift::forChannel(c, p.driftEnabled);
                    auto& s = chain[static_cast<size_t>(c)];

                    s.inXformer.update(p.isMicMode, p.lowImpedance, drift);
                    s.preamp.update(p.isMicMode, p.gainDb, drift);
                    s.hpf.update(p.eqEnabled ? p.hpfIndex : 0, drift);
                    s.shelves.update(p.lowFreqIndex,
                                     p.eqEnabled ? p.lowGainDb : 0.0f,
                                     p.eqEnabled ? p.highGainDb : 0.0f,
                                     drift);
                    s.mid.update(p.midFreqIndex,
                                 p.eqEnabled ? p.midGainDb : 0.0f,
                                 drift);
                    s.outIron.update(p.outputDb, drift);

                    float* data = osBlock.getChannelPointer(static_cast<size_t>(c));
                    for (size_t i = 0; i < osSamples; ++i)
                    {
                        float x = data[i];
                        x = s.inXformer.processSample(x);
                        x = s.preamp.processSample(x);
                        x = s.hpf.processSample(x);
                        x = s.shelves.processSample(x);
                        x = s.mid.processSample(x);
                        x = s.outIron.processSample(x);
                        data[i] = x;
                    }
                }

                os.processSamplesDown(block);
            }

            if (p.polarityInv)
                buffer.applyGain(-1.0f);

            updateMeter(buffer);
        }

    private:
        struct ChannelChain
        {
            InputTransformerStage inXformer;
            PreampStage           preamp;
            HighPassStage         hpf;
            ShelfStage            shelves;
            MidInductorStage      mid;
            OutputIronStage       outIron;
        };

        void prepareStagesForOs(int osIdx) noexcept
        {
            const double osFactor = static_cast<double>(1 << (osIdx + 1));
            const double osRate = baseSampleRate * osFactor;
            for (auto& ch : chain)
            {
                ch.inXformer.prepare(osRate);
                ch.preamp.prepare(osRate);
                ch.hpf.prepare(osRate);
                ch.shelves.prepare(osRate);
                ch.mid.prepare(osRate);
                ch.outIron.prepare(osRate);
            }
        }

        void addAnalogNoise(juce::AudioBuffer<float>& buffer, int numCh, int numSamples,
                            bool isMic, float gainDb) noexcept
        {
            const float gainNorm = isMic ? std::clamp((gainDb - 20.0f) / 60.0f, 0.0f, 1.0f)
                                         : std::clamp((gainDb + 10.0f) / 30.0f, 0.0f, 1.0f);
            // Very subtle floor: ~-94 dBFS up to ~-76 dBFS at max gain.
            const float amp = dbToGain(-94.0f + gainNorm * 18.0f);
            for (int c = 0; c < numCh; ++c)
            {
                float* d = buffer.getWritePointer(c);
                uint32_t& st = rngState[static_cast<size_t>(c)];
                for (int i = 0; i < numSamples; ++i)
                {
                    st ^= st << 13;
                    st ^= st >> 17;
                    st ^= st << 5;
                    const float n = (static_cast<float>(st & 0x00FFFFFFu) / static_cast<float>(0x00800000u)) - 1.0f;
                    d[i] += n * amp;
                }
            }
        }

        void updateMeter(const juce::AudioBuffer<float>& buffer) noexcept
        {
            float pk = 0.0f;
            for (int c = 0; c < buffer.getNumChannels(); ++c)
                pk = std::max(pk, buffer.getMagnitude(c, 0, buffer.getNumSamples()));
            meterPeak.store(pk, std::memory_order_relaxed);
        }

        double baseSampleRate = 48000.0;
        int channels = 2;
        int maxSamples = 512;
        int currentOsIndex = 1; // default 4x

        std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, 3> oversamplers;
        std::array<ChannelChain, kMaxChannels> chain;
        std::array<uint32_t, kMaxChannels> rngState = { 0x13579BDFu, 0x2468ACE1u };
        std::atomic<float> meterPeak { 0.0f };
    };
}
