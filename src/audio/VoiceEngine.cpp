#include "audio/VoiceEngine.h"
#include "util/DiagnosticsLog.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float kFastFadeMs = 5.0f;

float readLinear (const float* data, int numSamples, double pos) noexcept
{
    if (pos < 0.0 || pos >= static_cast<double> (numSamples))
        return 0.0f;

    const int i0 = static_cast<int> (pos);
    const int i1 = (i0 + 1 < numSamples) ? (i0 + 1) : i0;
    const float frac = static_cast<float> (pos - static_cast<double> (i0));
    return data[i0] + frac * (data[i1] - data[i0]);
}
} // namespace

void VoiceEngine::prepare (double sampleRate)
{
    hostSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
    for (auto& st : stretchers)
        st.prepare (hostSampleRate, 2, kScratchSize);
    reset();
}

void VoiceEngine::reset() noexcept
{
    for (auto& v : voices)
        v = Voice {};
    for (auto& st : stretchers)
        st.reset();
    globalAge = 0;
    activeChopId.store (0, std::memory_order_release);
    activeChopPlayhead.store (-1, std::memory_order_release);
}

void VoiceEngine::stopAllVoices() noexcept
{
    for (auto& v : voices)
    {
        if (v.active && v.envStage != EnvStage::FastFade)
            stealVoice (v);
    }
    activeChopId.store (0, std::memory_order_release);
    activeChopPlayhead.store (-1, std::memory_order_release);
}

void VoiceEngine::handleMidi (const juce::MidiBuffer& midiMessages, const AudioSnapshot* snapshot) noexcept
{
    if (snapshot == nullptr)
        return;

    if (snapshot->appMode == AppMode::Sampler && (snapshot->sample == nullptr || snapshot->chops.empty()))
        return;

    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            if (snapshot->appMode == AppMode::Drums)
                noteOnDrum (msg.getNoteNumber(), msg.getFloatVelocity(), *snapshot);
            else
                noteOn (msg.getNoteNumber(), msg.getFloatVelocity(), *snapshot);
        }
        else if (msg.isNoteOff())
        {
            noteOff (msg.getNoteNumber());
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            stopAllVoices();
        }
    }
}

void VoiceEngine::noteOnDrum (int midiNote, float velocity, const AudioSnapshot& snapshot) noexcept
{
    const DrumPad* targetPad = nullptr;
    for (const auto& pad : snapshot.drumPads)
    {
        if (pad.assignedNote == midiNote)
        {
            targetPad = &pad;
            break;
        }
    }

    if (targetPad == nullptr || ! targetPad->hasSample())
        return;

    if (targetPad->muted)
        return;

    if (snapshot.anyDrumSoloed && ! targetPad->soloed)
        return;

    DiagnosticsLog::instance().pushAudioEvent (LogCategory::AudioMidi, midiNote,
                                               1000 + targetPad->slotIndex,
                                               targetPad->pitchSemitones);

    // Choke groups: cut off any other active drum voice in the same non-None group.
    if (targetPad->chokeGroup != ChokeGroup::None)
    {
        for (auto& v : voices)
        {
            if (v.active && v.drumPadIndex >= 0
                && v.chokeGroup == targetPad->chokeGroup
                && v.envStage != EnvStage::FastFade)
            {
                stealVoice (v);
            }
        }
    }

    const int voiceIdx = findFreeVoiceIndex();
    auto& v = voices[static_cast<size_t> (voiceIdx)];
    v = Voice {};
    v.active = true;
    v.chopId = 0;
    v.drumPadIndex = targetPad->slotIndex;
    v.chokeGroup = targetPad->chokeGroup;
    v.midiNote = midiNote;
    v.ageCounter = ++globalAge;
    v.startSample = 0;
    v.endSample = targetPad->asset->numSamples();
    v.reverse = targetPad->reverse;
    v.readPos = v.reverse ? static_cast<double> (v.endSample - 1) : 0.0;
    v.behavior = targetPad->playbackBehavior;

    // Punchy zero-latency varispeed playback for drum one-shots
    v.totalPitchSt = juce::jlimit (-24.0f, 24.0f, targetPad->pitchSemitones);
    const double srcRate = targetPad->asset->sourceSampleRate;
    const double srRatio = (srcRate > 0.0 && hostSampleRate > 0.0) ? (srcRate / hostSampleRate) : 1.0;
    v.stretchRatio = static_cast<float> (srRatio);
    v.useSpectral = false;
    v.playbackRate = srRatio * std::pow (2.0, static_cast<double> (v.totalPitchSt) / 12.0);

    const float padGain = std::pow (10.0f, targetPad->gainDb / 20.0f);
    const float velGain = snapshot.velocitySensitive ? juce::jlimit (0.05f, 1.0f, velocity) : 1.0f;
    v.gainLinear = padGain * velGain;

    const auto msToSamples = [this] (float ms) noexcept -> float
    {
        return juce::jmax (1.0f, static_cast<float> (hostSampleRate) * (ms * 0.001f));
    };

    v.sustainLevel = juce::jlimit (0.0f, 1.0f, targetPad->adsr.sustain);
    v.attackInc = 1.0f / msToSamples (juce::jmax (0.5f, targetPad->adsr.attackMs));
    v.decayDec = (1.0f - v.sustainLevel) / msToSamples (juce::jmax (1.0f, targetPad->adsr.decayMs));
    v.releaseDec = 1.0f / msToSamples (juce::jmax (2.0f, targetPad->adsr.releaseMs));
    v.fastFadeDec = 1.0f / msToSamples (kFastFadeMs);
    v.envLevel = 0.0f;
    v.envStage = EnvStage::Attack;
}

void VoiceEngine::noteOn (int midiNote, float velocity, const AudioSnapshot& snapshot) noexcept
{
    const Chop* targetChop = nullptr;
    float extraPitchSt = 0.0f;

    if (snapshot.playbackMode == PlaybackMode::Keyboard)
    {
        for (const auto& c : snapshot.chops)
        {
            if (c.id == snapshot.selectedChopId)
            {
                targetChop = &c;
                break;
            }
        }
        if (targetChop == nullptr)
            targetChop = &snapshot.chops.front();

        extraPitchSt = static_cast<float> (midiNote - snapshot.keyboardRootNote);
    }
    else
    {
        for (const auto& c : snapshot.chops)
        {
            if (c.assignedNote == midiNote)
            {
                targetChop = &c;
                break;
            }
        }
    }

    if (targetChop == nullptr)
    {
        DiagnosticsLog::instance().pushAudioEvent (LogCategory::AudioMidi, midiNote, -1,
                                                   static_cast<float> (snapshot.playbackMode));
        return;
    }

    const auto& stretch = targetChop->stretchOverride.value_or (snapshot.globalStretch);
    const float effectivePitch = stretch.pitchSemitones + extraPitchSt;

    DiagnosticsLog::instance().pushAudioEvent (LogCategory::AudioMidi, midiNote,
                                               static_cast<int32_t> (targetChop->id),
                                               effectivePitch);
    DiagnosticsLog::instance().pushAudioEvent (LogCategory::ChopState,
                                               targetChop->startSample,
                                               targetChop->endSample,
                                               static_cast<float> (targetChop->assignedNote));

    const bool isPlayThru = (snapshot.globalEndBehavior == ChopEndBehavior::PlayThrough)
                            || (targetChop->endBehavior == ChopEndBehavior::PlayThrough);

    if (targetChop->voiceMode == VoiceMode::Mono)
    {
        for (auto& v : voices)
        {
            if (v.active && v.envStage != EnvStage::FastFade)
                stealVoice (v);
        }
    }
    else if (isPlayThru)
    {
        // In Play Thru + Poly mode, re-triggering the same chop/note cuts off its previous tail cleanly
        for (auto& v : voices)
        {
            if (v.active && v.chopId == targetChop->id && v.midiNote == midiNote
                && v.envStage != EnvStage::FastFade)
            {
                stealVoice (v);
            }
        }
    }

    const int voiceIdx = findFreeVoiceIndex();
    triggerVoice (voices[static_cast<size_t> (voiceIdx)],
                  voiceIdx,
                  *targetChop,
                  midiNote,
                  velocity,
                  extraPitchSt,
                  stretch,
                  snapshot.velocitySensitive,
                  snapshot.globalEndBehavior,
                  snapshot.declickMode,
                  snapshot.sample->sourceSampleRate,
                  snapshot.sample->numSamples());
}

void VoiceEngine::noteOff (int midiNote) noexcept
{
    for (auto& v : voices)
    {
        if (v.active && v.midiNote == midiNote && v.behavior == ChopPlaybackBehavior::Hold)
        {
            if (v.envStage != EnvStage::Release && v.envStage != EnvStage::FastFade)
                v.envStage = EnvStage::Release;
        }
    }
}

void VoiceEngine::triggerVoice (Voice& v,
                                int voiceIndex,
                                const Chop& chop,
                                int midiNote,
                                float velocity,
                                float extraPitchSemitones,
                                const StretchSettings& stretch,
                                bool velocitySensitive,
                                ChopEndBehavior globalEndBehavior,
                                DeclickMode declickMode,
                                double sourceSampleRate,
                                int sourceLength) noexcept
{
    v = Voice {};
    v.active = true;
    v.chopId = chop.id;
    v.midiNote = midiNote;
    v.ageCounter = ++globalAge;
    v.reverse = chop.reverse;

    const int chopStart = juce::jmax (0, chop.startSample);
    const int chopEnd = juce::jmax (chopStart + 1, chop.endSample);
    const int fullLen = juce::jmax (chopEnd, sourceLength);

    const bool playThru = (globalEndBehavior == ChopEndBehavior::PlayThrough)
                          || (chop.endBehavior == ChopEndBehavior::PlayThrough);

    float minDeclickInMs = 0.0f;
    float minDeclickOutMs = 0.0f;
    int bleedSamples = 0;
    if (declickMode == DeclickMode::Soft)
    {
        minDeclickInMs = 5.0f;
        minDeclickOutMs = 10.0f;
    }
    else if (declickMode == DeclickMode::Smooth)
    {
        minDeclickInMs = 15.0f;
        minDeclickOutMs = 30.0f;
        bleedSamples = static_cast<int> (hostSampleRate * 0.030);
    }

    if (playThru)
    {
        v.startSample = v.reverse ? 0 : chopStart;
        v.endSample = v.reverse ? chopEnd : fullLen;
    }
    else
    {
        v.startSample = v.reverse ? juce::jmax (0, chopStart - bleedSamples) : chopStart;
        v.endSample = v.reverse ? chopEnd : juce::jmin (fullLen, chopEnd + bleedSamples);
    }

    v.readPos = v.reverse ? static_cast<double> (chopEnd - 1) : static_cast<double> (chopStart);
    v.behavior = chop.playbackBehavior;

    // Global pitch + Keyboard Mode offset; Spectral mode preserves chop length!
    v.totalPitchSt = juce::jlimit (-24.0f, 24.0f, stretch.pitchSemitones + extraPitchSemitones);
    const double srRatio = (sourceSampleRate > 0.0 && hostSampleRate > 0.0) ? (sourceSampleRate / hostSampleRate) : 1.0;
    v.stretchRatio = juce::jlimit (0.25f, 4.0f, stretch.ratio) * static_cast<float> (srRatio);
    v.useSpectral = (stretch.algorithm == StretchAlgorithm::Spectral);
    v.playbackRate = static_cast<double> (v.stretchRatio) * std::pow (2.0, static_cast<double> (v.totalPitchSt) / 12.0);

    if (v.useSpectral)
    {
        auto& st = stretchers[static_cast<size_t> (voiceIndex)];
        st.reset();
        st.setRatio (v.stretchRatio);
        st.setPitchSemitones (v.totalPitchSt);
    }

    const float chopGain = std::pow (10.0f, chop.gainDb / 20.0f);
    const float velGain = velocitySensitive ? juce::jlimit (0.05f, 1.0f, velocity) : 1.0f;
    v.gainLinear = chopGain * velGain;

    const auto msToSamples = [this] (float ms) noexcept -> float
    {
        return juce::jmax (1.0f, static_cast<float> (hostSampleRate) * (ms * 0.001f));
    };

    v.sustainLevel = juce::jlimit (0.0f, 1.0f, chop.adsr.sustain);
    const float effAttackMs = juce::jmax (juce::jmax (0.5f, chop.adsr.attackMs), minDeclickInMs);
    const float effReleaseMs = juce::jmax (juce::jmax (2.0f, chop.adsr.releaseMs), minDeclickOutMs);
    v.attackInc = 1.0f / msToSamples (effAttackMs);
    v.decayDec = (1.0f - v.sustainLevel) / msToSamples (juce::jmax (1.0f, chop.adsr.decayMs));
    v.releaseDec = 1.0f / msToSamples (effReleaseMs);
    v.fastFadeDec = 1.0f / msToSamples (kFastFadeMs);
    v.envLevel = 0.0f;
    v.envStage = EnvStage::Attack;
}

void VoiceEngine::stealVoice (Voice& v) noexcept
{
    v.envStage = EnvStage::FastFade;
    if (v.fastFadeDec <= 0.0f)
        v.fastFadeDec = 1.0f / juce::jmax (1.0f, static_cast<float> (hostSampleRate) * (kFastFadeMs * 0.001f));
}

int VoiceEngine::findFreeVoiceIndex() noexcept
{
    for (int i = 0; i < kMaxVoices; ++i)
    {
        if (! voices[static_cast<size_t> (i)].active)
            return i;
    }

    int oldestIdx = 0;
    uint64_t oldestAge = voices[0].ageCounter;
    for (int i = 1; i < kMaxVoices; ++i)
    {
        if (voices[static_cast<size_t> (i)].ageCounter < oldestAge)
        {
            oldestAge = voices[static_cast<size_t> (i)].ageCounter;
            oldestIdx = i;
        }
    }
    return oldestIdx;
}

float VoiceEngine::advanceEnvelope (Voice& v) noexcept
{
    switch (v.envStage)
    {
        case EnvStage::Idle:
            v.active = false;
            return 0.0f;

        case EnvStage::Attack:
            v.envLevel += v.attackInc;
            if (v.envLevel >= 1.0f)
            {
                v.envLevel = 1.0f;
                v.envStage = EnvStage::Decay;
            }
            return v.envLevel;

        case EnvStage::Decay:
            v.envLevel -= v.decayDec;
            if (v.envLevel <= v.sustainLevel)
            {
                v.envLevel = v.sustainLevel;
                v.envStage = EnvStage::Sustain;
            }
            return v.envLevel;

        case EnvStage::Sustain:
            return v.sustainLevel;

        case EnvStage::Release:
            v.envLevel -= v.releaseDec;
            if (v.envLevel <= 0.0f)
            {
                v.envLevel = 0.0f;
                v.envStage = EnvStage::Idle;
                v.active = false;
            }
            return v.envLevel;

        case EnvStage::FastFade:
            v.envLevel -= v.fastFadeDec;
            if (v.envLevel <= 0.0f)
            {
                v.envLevel = 0.0f;
                v.envStage = EnvStage::Idle;
                v.active = false;
            }
            return v.envLevel;
    }

    return 0.0f;
}

void VoiceEngine::renderAdd (juce::AudioBuffer<float>& outputBuffer,
                             int startSample,
                             int numSamples,
                             const AudioSnapshot* snapshot) noexcept
{
    if (snapshot == nullptr)
        return;

    const int outChannels = outputBuffer.getNumChannels();

    for (int vi = 0; vi < kMaxVoices; ++vi)
    {
        auto& v = voices[static_cast<size_t> (vi)];
        if (! v.active)
            continue;

        const SampleAsset* activeAsset = nullptr;
        if (v.drumPadIndex >= 0 && v.drumPadIndex < kNumDrumPads)
            activeAsset = snapshot->drumPads[static_cast<size_t> (v.drumPadIndex)].asset.get();
        else
            activeAsset = snapshot->sample.get();

        if (activeAsset == nullptr)
        {
            v.active = false;
            continue;
        }

        const auto& srcBuf = activeAsset->buffer;
        const int srcChannels = srcBuf.getNumChannels();
        const int srcLength = srcBuf.getNumSamples();
        if (srcChannels <= 0 || srcLength <= 0)
        {
            v.active = false;
            continue;
        }

        const float* srcL = srcBuf.getReadPointer (0);
        const float* srcR = srcBuf.getReadPointer (srcChannels > 1 ? 1 : 0);

        if (v.useSpectral)
        {
            auto& st = stretchers[static_cast<size_t> (vi)];
            int offset = 0;
            while (offset < numSamples && v.active)
            {
                const int chunkOut = std::min (kScratchSize, numSamples - offset);
                const int maxIn = std::min (static_cast<int> (inScratchL.size()),
                                            std::max (1, static_cast<int> (std::ceil (static_cast<double> (chunkOut) * v.stretchRatio)) + 4));

                int availIn = 0;
                for (int k = 0; k < maxIn; ++k)
                {
                    const int sIdx = v.reverse
                                         ? (static_cast<int> (v.readPos) - k)
                                         : (static_cast<int> (v.readPos) + k);
                    if (sIdx < v.startSample || sIdx >= v.endSample || sIdx < 0 || sIdx >= srcLength)
                        break;

                    inScratchL[static_cast<size_t> (k)] = srcL[sIdx];
                    inScratchR[static_cast<size_t> (k)] = srcR[sIdx];
                    ++availIn;
                }

                // Zero-pad if near end of chop so stretcher finishes smoothly
                if (availIn < maxIn)
                {
                    std::fill_n (inScratchL.data() + availIn, maxIn - availIn, 0.0f);
                    std::fill_n (inScratchR.data() + availIn, maxIn - availIn, 0.0f);
                }

                const float* inPtrs[] = { inScratchL.data(), inScratchR.data() };
                float* outPtrs[] = { outScratchL.data(), outScratchR.data() };
                const int consumed = st.process (inPtrs, maxIn, outPtrs, chunkOut, 2);

                for (int i = 0; i < chunkOut; ++i)
                {
                    const float env = advanceEnvelope (v);
                    if (! v.active)
                        break;

                    const float amp = env * v.gainLinear;
                    if (outChannels >= 2)
                    {
                        outputBuffer.addSample (0, startSample + offset + i, outScratchL[static_cast<size_t> (i)] * amp);
                        outputBuffer.addSample (1, startSample + offset + i, outScratchR[static_cast<size_t> (i)] * amp);
                    }
                    else if (outChannels == 1)
                    {
                        outputBuffer.addSample (0, startSample + offset + i, outScratchL[static_cast<size_t> (i)] * amp);
                    }
                }

                v.readPos += v.reverse ? -static_cast<double> (consumed) : static_cast<double> (consumed);
                if (availIn <= 0)
                {
                    if (v.envStage != EnvStage::FastFade)
                        v.envStage = EnvStage::Release;
                    if (v.envLevel <= 1e-4f)
                        v.active = false;
                }

                offset += chunkOut;
            }
        }
        else
        {
            // Varispeed / Repitch (classic vinyl/MPC pitch-follows-speed)
            for (int i = 0; i < numSamples; ++i)
            {
                const float env = advanceEnvelope (v);
                if (! v.active)
                    break;

                const float amp = env * v.gainLinear;

                if (outChannels >= 2)
                {
                    outputBuffer.addSample (0, startSample + i, readLinear (srcL, srcLength, v.readPos) * amp);
                    outputBuffer.addSample (1, startSample + i, readLinear (srcR, srcLength, v.readPos) * amp);
                }
                else if (outChannels == 1)
                {
                    outputBuffer.addSample (0, startSample + i, readLinear (srcL, srcLength, v.readPos) * amp);
                }

                if (v.reverse)
                {
                    v.readPos -= v.playbackRate;
                    if (v.readPos < static_cast<double> (v.startSample))
                    {
                        if (v.envStage != EnvStage::FastFade)
                            v.envStage = EnvStage::Release;
                        if (v.readPos < 0.0)
                        {
                            v.active = false;
                            break;
                        }
                    }
                }
                else
                {
                    v.readPos += v.playbackRate;
                    if (v.readPos >= static_cast<double> (v.endSample))
                    {
                        if (v.envStage != EnvStage::FastFade)
                            v.envStage = EnvStage::Release;
                        if (v.readPos >= static_cast<double> (srcLength))
                        {
                            v.active = false;
                            break;
                        }
                    }
                }
            }
        }
    }

    // Publish latest active Sampler chop for real-time timeline highlighting
    uint32_t newestChopId = 0;
    int newestPos = -1;
    uint64_t newestAge = 0;
    for (const auto& v : voices)
    {
        if (v.active && v.drumPadIndex < 0
            && v.envStage != EnvStage::FastFade && v.envStage != EnvStage::Idle
            && v.ageCounter >= newestAge)
        {
            newestAge = v.ageCounter;
            newestChopId = v.chopId;
            newestPos = static_cast<int> (std::llround (v.readPos));
        }
    }
    activeChopId.store (newestChopId, std::memory_order_release);
    activeChopPlayhead.store (newestPos, std::memory_order_release);
}
