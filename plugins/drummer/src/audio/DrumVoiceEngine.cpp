#include "audio/DrumVoiceEngine.h"
#include "util/DiagnosticsLog.h"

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

void DrumVoiceEngine::prepare (double sampleRate)
{
    hostSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
    reset();
}

void DrumVoiceEngine::reset() noexcept
{
    for (auto& v : voices)
        v = Voice {};
    globalAge = 0;
}

void DrumVoiceEngine::stopAllVoices() noexcept
{
    for (auto& v : voices)
    {
        if (v.active && v.envStage != EnvStage::FastFade)
            stealVoice (v);
    }
}

void DrumVoiceEngine::handleMidi (const juce::MidiBuffer& midiMessages, const DrummerSnapshot* snapshot) noexcept
{
    if (snapshot == nullptr)
        return;

    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            noteOn (msg.getNoteNumber(), msg.getFloatVelocity(), *snapshot);
        else if (msg.isNoteOff())
            noteOff (msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            stopAllVoices();
    }
}

void DrumVoiceEngine::noteOn (int midiNote, float velocity, const DrummerSnapshot& snapshot) noexcept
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
                                               targetPad->slotIndex, targetPad->pitchSemitones);

    if (targetPad->chokeGroup != ChokeGroup::None)
    {
        for (auto& v : voices)
        {
            if (v.active && v.chokeGroup == targetPad->chokeGroup && v.envStage != EnvStage::FastFade)
                stealVoice (v);
        }
    }

    const int voiceIdx = findFreeVoiceIndex();
    auto& v = voices[static_cast<size_t> (voiceIdx)];
    v = Voice {};
    v.active = true;
    v.drumPadIndex = targetPad->slotIndex;
    v.chokeGroup = targetPad->chokeGroup;
    v.midiNote = midiNote;
    v.ageCounter = ++globalAge;
    v.startSample = 0;
    v.endSample = targetPad->asset->numSamples();
    v.reverse = targetPad->reverse;
    v.readPos = v.reverse ? static_cast<double> (v.endSample - 1) : 0.0;
    v.behavior = targetPad->playbackBehavior;

    const float pitchSt = juce::jlimit (-24.0f, 24.0f, targetPad->pitchSemitones);
    const double srcRate = targetPad->asset->sourceSampleRate;
    const double srRatio = (srcRate > 0.0 && hostSampleRate > 0.0) ? (srcRate / hostSampleRate) : 1.0;
    v.playbackRate = srRatio * std::pow (2.0, static_cast<double> (pitchSt) / 12.0);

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

void DrumVoiceEngine::noteOff (int midiNote) noexcept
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

void DrumVoiceEngine::stealVoice (Voice& v) noexcept
{
    v.envStage = EnvStage::FastFade;
    if (v.fastFadeDec <= 0.0f)
        v.fastFadeDec = 1.0f / juce::jmax (1.0f, static_cast<float> (hostSampleRate) * (kFastFadeMs * 0.001f));
}

int DrumVoiceEngine::findFreeVoiceIndex() noexcept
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

float DrumVoiceEngine::advanceEnvelope (Voice& v) noexcept
{
    switch (v.envStage)
    {
        case EnvStage::Idle:
            v.active = false;
            return 0.0f;
        case EnvStage::Attack:
            v.envLevel += v.attackInc;
            if (v.envLevel >= 1.0f) { v.envLevel = 1.0f; v.envStage = EnvStage::Decay; }
            return v.envLevel;
        case EnvStage::Decay:
            v.envLevel -= v.decayDec;
            if (v.envLevel <= v.sustainLevel) { v.envLevel = v.sustainLevel; v.envStage = EnvStage::Sustain; }
            return v.envLevel;
        case EnvStage::Sustain:
            return v.sustainLevel;
        case EnvStage::Release:
            v.envLevel -= v.releaseDec;
            if (v.envLevel <= 0.0f) { v.envLevel = 0.0f; v.envStage = EnvStage::Idle; v.active = false; }
            return v.envLevel;
        case EnvStage::FastFade:
            v.envLevel -= v.fastFadeDec;
            if (v.envLevel <= 0.0f) { v.envLevel = 0.0f; v.envStage = EnvStage::Idle; v.active = false; }
            return v.envLevel;
    }
    return 0.0f;
}

void DrumVoiceEngine::renderAdd (juce::AudioBuffer<float>& outputBuffer,
                                 int startSample,
                                 int numSamples,
                                 const DrummerSnapshot* snapshot) noexcept
{
    if (snapshot == nullptr)
        return;

    const int outChannels = outputBuffer.getNumChannels();

    for (auto& v : voices)
    {
        if (! v.active || v.drumPadIndex < 0 || v.drumPadIndex >= kNumDrumPads)
            continue;

        const SampleAsset* asset = snapshot->drumPads[static_cast<size_t> (v.drumPadIndex)].asset.get();
        if (asset == nullptr)
        {
            v.active = false;
            continue;
        }

        const auto& srcBuf = asset->buffer;
        const int srcChannels = srcBuf.getNumChannels();
        const int srcLength = srcBuf.getNumSamples();
        if (srcChannels <= 0 || srcLength <= 0)
        {
            v.active = false;
            continue;
        }

        const float* srcL = srcBuf.getReadPointer (0);
        const float* srcR = srcBuf.getReadPointer (srcChannels > 1 ? 1 : 0);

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
                    if (v.readPos < 0.0) { v.active = false; break; }
                }
            }
            else
            {
                v.readPos += v.playbackRate;
                if (v.readPos >= static_cast<double> (v.endSample))
                {
                    if (v.envStage != EnvStage::FastFade)
                        v.envStage = EnvStage::Release;
                    if (v.readPos >= static_cast<double> (srcLength)) { v.active = false; break; }
                }
            }
        }
    }
}
