#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "util/DiagnosticsLog.h"

DrummerAudioProcessor::DrummerAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    state.onStateChanged = [this]() { notifyStateChanged(); };
    const juce::PluginHostType host;
    DiagnosticsLog::instance().log (LogCategory::System,
        "Drummer init | host=" + juce::String (host.getHostDescription()));
}

void DrummerAudioProcessor::prepareToPlay (double sampleRate, int)
{
    const double sr = (sampleRate > 0.0) ? sampleRate : 44100.0;
    voiceEngine.prepare (sr);
    midiCollector.reset (sr);
}

void DrummerAudioProcessor::releaseResources()
{
    voiceEngine.reset();
}

bool DrummerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void DrummerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    midiCollector.removeNextBlockOfMessages (midiMessages, buffer.getNumSamples());

    if (stopAllRequested.exchange (false, std::memory_order_acq_rel))
        voiceEngine.stopAllVoices();

    const auto snap = state.getAudioSnapshot();
    voiceEngine.handleMidi (midiMessages, snap.get());
    voiceEngine.renderAdd (buffer, 0, buffer.getNumSamples(), snap.get());
}

juce::AudioProcessorEditor* DrummerAudioProcessor::createEditor()
{
    return new DrummerAudioProcessorEditor (*this);
}

void DrummerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree root ("DrummerSession");
    root.setProperty ("version", 1, nullptr);
    root.setProperty ("selectedDrumPad", state.getSelectedDrumPadIndex(), nullptr);
    root.setProperty ("velocitySensitive", state.isVelocitySensitive(), nullptr);
    root.setProperty ("lastFolder", state.getLastFolder(), nullptr);

    const auto& vc = state.getInputViewConfig();
    root.setProperty ("inputViewMode", static_cast<int> (vc.mode), nullptr);
    root.setProperty ("midiKeyCount", vc.midiKeyCount, nullptr);
    root.setProperty ("baseOctave", vc.baseOctave, nullptr);

    juce::ValueTree padsNode ("DrumPads");
    for (const auto& p : state.getDrumPads())
    {
        juce::ValueTree n ("Pad");
        n.setProperty ("slotIndex", p.slotIndex, nullptr);
        n.setProperty ("name", juce::String (p.name), nullptr);
        n.setProperty ("filePath", juce::String (p.filePath), nullptr);
        n.setProperty ("assignedNote", p.assignedNote, nullptr);
        n.setProperty ("gainDb", p.gainDb, nullptr);
        n.setProperty ("pitchSemitones", p.pitchSemitones, nullptr);
        n.setProperty ("attackMs", p.adsr.attackMs, nullptr);
        n.setProperty ("decayMs", p.adsr.decayMs, nullptr);
        n.setProperty ("sustain", p.adsr.sustain, nullptr);
        n.setProperty ("releaseMs", p.adsr.releaseMs, nullptr);
        n.setProperty ("reverse", p.reverse, nullptr);
        n.setProperty ("playbackBehavior", static_cast<int> (p.playbackBehavior), nullptr);
        n.setProperty ("muted", p.muted, nullptr);
        n.setProperty ("soloed", p.soloed, nullptr);
        n.setProperty ("chokeGroup", static_cast<int> (p.chokeGroup), nullptr);
        padsNode.appendChild (n, nullptr);
    }
    root.appendChild (padsNode, nullptr);

    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, destData);
}

void DrummerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;

    const auto root = juce::ValueTree::fromXml (*xml);
    if (! root.isValid() || ! root.hasType ("DrummerSession"))
        return;

    state.selectDrumPad (static_cast<int> (root.getProperty ("selectedDrumPad", 0)));
    state.setVelocitySensitive (static_cast<bool> (root.getProperty ("velocitySensitive", true)));
    state.setLastFolder (root.getProperty ("lastFolder").toString());

    InputViewConfig vc;
    vc.mode = static_cast<InputViewMode> (static_cast<int> (root.getProperty ("inputViewMode", 0)));
    vc.midiKeyCount = static_cast<int> (root.getProperty ("midiKeyCount", 25));
    vc.baseOctave = static_cast<int> (root.getProperty ("baseOctave", 2));
    state.setInputViewConfig (vc);

    if (const auto padsNode = root.getChildWithName ("DrumPads"); padsNode.isValid())
    {
        for (int i = 0; i < padsNode.getNumChildren(); ++i)
        {
            const auto n = padsNode.getChild (i);
            const int slot = juce::jlimit (0, kNumDrumPads - 1, static_cast<int> (n.getProperty ("slotIndex", i)));
            DrumPad p;
            p.slotIndex = slot;
            p.name = n.getProperty ("name").toString().toStdString();
            p.filePath = n.getProperty ("filePath").toString().toStdString();
            p.assignedNote = static_cast<int> (n.getProperty ("assignedNote", 36 + slot));
            p.gainDb = static_cast<float> (n.getProperty ("gainDb", 0.0));
            p.pitchSemitones = static_cast<float> (n.getProperty ("pitchSemitones", 0.0));
            p.adsr.attackMs = static_cast<float> (n.getProperty ("attackMs", 5.0));
            p.adsr.decayMs = static_cast<float> (n.getProperty ("decayMs", 120.0));
            p.adsr.sustain = static_cast<float> (n.getProperty ("sustain", 1.0));
            p.adsr.releaseMs = static_cast<float> (n.getProperty ("releaseMs", 40.0));
            p.reverse = static_cast<bool> (n.getProperty ("reverse", false));
            p.playbackBehavior = static_cast<ChopPlaybackBehavior> (static_cast<int> (n.getProperty ("playbackBehavior", 1)));
            p.muted = static_cast<bool> (n.getProperty ("muted", false));
            p.soloed = static_cast<bool> (n.getProperty ("soloed", false));
            p.chokeGroup = static_cast<ChokeGroup> (static_cast<uint8_t> (static_cast<int> (n.getProperty ("chokeGroup", 0))));
            state.updateDrumPad (slot, p);

            if (! p.filePath.empty())
                loadDrumPadFile (slot, juce::File (juce::String (p.filePath)));
        }
    }
}

void DrummerAudioProcessor::loadDrumPadFile (int slotIndex, const juce::File& file)
{
    if (slotIndex < 0 || slotIndex >= kNumDrumPads)
        return;

    fileLoader.loadIndependentAsync (file, [this, slotIndex, file] (std::shared_ptr<const SampleAsset> asset, juce::String error)
    {
        if (asset == nullptr)
        {
            lastLoadError = "Pad " + juce::String (slotIndex + 1) + ": " + (error.isNotEmpty() ? error : "Could not load file.");
            DiagnosticsLog::instance().log (LogCategory::ChopState, lastLoadError + " | " + file.getFullPathName());
            notifyStateChanged();
            return;
        }

        lastLoadError.clear();
        state.setDrumPadAsset (slotIndex, asset);
        DiagnosticsLog::instance().log (LogCategory::ChopState,
            "Pad " + juce::String (slotIndex + 1) + " loaded: " + asset->file.getFullPathName());
    });
}

void DrummerAudioProcessor::sendUiNoteOn (int midiNote, float velocity)
{
    auto msg = juce::MidiMessage::noteOn (1, juce::jlimit (0, 127, midiNote), juce::jlimit (0.05f, 1.0f, velocity));
    msg.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
    midiCollector.addMessageToQueue (msg);
}

void DrummerAudioProcessor::sendUiNoteOff (int midiNote)
{
    auto msg = juce::MidiMessage::noteOff (1, juce::jlimit (0, 127, midiNote));
    msg.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
    midiCollector.addMessageToQueue (msg);
}

void DrummerAudioProcessor::stopAllVoices() noexcept
{
    stopAllRequested.store (true, std::memory_order_release);
}

void DrummerAudioProcessor::notifyStateChanged()
{
    if (onStateChanged)
        onStateChanged();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DrummerAudioProcessor();
}
