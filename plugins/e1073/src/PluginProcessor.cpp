#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "util/DiagnosticsLog.h"

E1073AudioProcessor::E1073AudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "E1073Params", e1073::createParameterLayout())
{
    e1073::DiagnosticsLog::instance().log(e1073::LogCategory::System, "E1073AudioProcessor constructed");
}

void E1073AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const int inCh = getTotalNumInputChannels();
    const int outCh = getTotalNumOutputChannels();
    const int numCh = std::max(inCh, outCh);
    engine.prepare(sampleRate, samplesPerBlock, std::clamp(numCh, 1, 2));
    lastReportedLatency = engine.getLatencySamples();
    setLatencySamples(lastReportedLatency);
    telemetryCountdown = 1;

    e1073::DiagnosticsLog::instance().log(e1073::LogCategory::System,
        "prepareToPlay fs=" + juce::String(sampleRate, 1)
        + " block=" + juce::String(samplesPerBlock)
        + " inCh=" + juce::String(inCh)
        + " outCh=" + juce::String(outCh)
        + " latency=" + juce::String(lastReportedLatency));
}

void E1073AudioProcessor::releaseResources()
{
    engine.reset();
    e1073::DiagnosticsLog::instance().log(e1073::LogCategory::System, "releaseResources");
}

bool E1073AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    // Allow mono->mono, stereo->stereo, and mono->stereo.
    return (in == out) || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());
}

e1073::EngineParams E1073AudioProcessor::readParams() const noexcept
{
    e1073::EngineParams p;
    p.isMicMode    = apvts.getRawParameterValue(e1073::paramId::micMode)->load() > 0.5f;
    p.lowImpedance = apvts.getRawParameterValue(e1073::paramId::lowImpedance)->load() > 0.5f;
    p.padEnabled   = apvts.getRawParameterValue(e1073::paramId::pad)->load() > 0.5f;
    p.polarityInv  = apvts.getRawParameterValue(e1073::paramId::polarity)->load() > 0.5f;

    const float lineG = apvts.getRawParameterValue(e1073::paramId::lineGain)->load();
    const float micG  = apvts.getRawParameterValue(e1073::paramId::micGain)->load();
    p.gainDb = p.isMicMode ? micG : lineG;

    p.hpfIndex     = static_cast<int>(std::lround(apvts.getRawParameterValue(e1073::paramId::hpfFreq)->load()));
    p.lowFreqIndex = static_cast<int>(std::lround(apvts.getRawParameterValue(e1073::paramId::lowFreq)->load()));
    p.lowGainDb    = apvts.getRawParameterValue(e1073::paramId::lowGain)->load();
    p.midFreqIndex = static_cast<int>(std::lround(apvts.getRawParameterValue(e1073::paramId::midFreq)->load()));
    p.midGainDb    = apvts.getRawParameterValue(e1073::paramId::midGain)->load();
    p.highGainDb   = apvts.getRawParameterValue(e1073::paramId::highGain)->load();
    p.eqEnabled    = apvts.getRawParameterValue(e1073::paramId::eqEnabled)->load() > 0.5f;

    p.outputDb     = apvts.getRawParameterValue(e1073::paramId::outputDb)->load();
    p.osIndex      = static_cast<int>(std::lround(apvts.getRawParameterValue(e1073::paramId::oversampling)->load()));
    p.driftEnabled = apvts.getRawParameterValue(e1073::paramId::drift)->load() > 0.5f;
    p.noiseEnabled = apvts.getRawParameterValue(e1073::paramId::noise)->load() > 0.5f;
    p.bypass       = apvts.getRawParameterValue(e1073::paramId::bypass)->load() > 0.5f;
    return p;
}

void E1073AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalIn  = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    // Handle mono-in / stereo-out cleanly by copying ch0 -> ch1.
    if (totalIn == 1 && totalOut >= 2 && buffer.getNumChannels() >= 2)
        buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);
    else
        for (int i = totalIn; i < totalOut; ++i)
            buffer.clear(i, 0, numSamples);

    float inPeak = 0.0f;
    const bool logThisBlock = (telemetryCountdown == 0) || (--telemetryCountdown == 0);
    if (logThisBlock)
    {
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            inPeak = std::max(inPeak, buffer.getMagnitude(c, 0, numSamples));
    }

    const auto params = readParams();
    engine.process(buffer, params);

    if (logThisBlock)
    {
        telemetryCountdown = 64;
        float outPeak = 0.0f;
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            outPeak = std::max(outPeak, buffer.getMagnitude(c, 0, numSamples));

        e1073::AudioTelemetry ev;
        ev.numCh = buffer.getNumChannels();
        ev.numSamples = numSamples;
        ev.inPeak = inPeak;
        ev.outPeak = outPeak;
        ev.gainDb = params.gainDb;
        ev.outDb = params.outputDb;
        ev.flags = static_cast<uint8_t>((params.bypass ? 1u : 0u)
                                      | (params.eqEnabled ? 2u : 0u)
                                      | (params.isMicMode ? 4u : 0u)
                                      | (params.padEnabled ? 8u : 0u));
        e1073::DiagnosticsLog::instance().pushTelemetry(ev);
    }

    const int lat = engine.getLatencySamples();
    if (lat != lastReportedLatency)
    {
        lastReportedLatency = lat;
        setLatencySamples(lat);
    }
}

void E1073AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void E1073AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* E1073AudioProcessor::createEditor()
{
    return new E1073AudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new E1073AudioProcessor();
}
