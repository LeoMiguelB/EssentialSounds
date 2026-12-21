#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "util/DiagnosticsLog.h"

#include <algorithm>
#include <cmath>

SamplingPluginAudioProcessor::SamplingPluginAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    sessionState.onStateChanged = [this]() { notifyStateChanged(); };
    const juce::PluginHostType host;
    DiagnosticsLog::instance().log (LogCategory::System,
        "Processor init | wrapper=" + juce::String (getWrapperTypeDescription (wrapperType))
        + " | host=" + juce::String (host.getHostDescription()));

   #if JUCE_DEBUG
    juce::MessageManager::callAsync ([this]()
    {
        const juce::File devSample ("E:\\Music\\beat-projects\\dec-2026\\12-18-2026\\12-18-2026.wav");
        if (devSample.existsAsFile() && sessionState.getSample() == nullptr)
        {
            DiagnosticsLog::instance().log (LogCategory::System, "Debug preload: " + devSample.getFullPathName());
            loadSampleFile (devSample);
        }
    });
   #endif
}

const juce::String SamplingPluginAudioProcessor::getName() const { return JucePlugin_Name; }
bool SamplingPluginAudioProcessor::acceptsMidi() const { return true; }
bool SamplingPluginAudioProcessor::producesMidi() const { return false; }
bool SamplingPluginAudioProcessor::isMidiEffect() const { return false; }
double SamplingPluginAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int SamplingPluginAudioProcessor::getNumPrograms() { return 1; }
int SamplingPluginAudioProcessor::getCurrentProgram() { return 0; }
void SamplingPluginAudioProcessor::setCurrentProgram (int index) { juce::ignoreUnused (index); }
const juce::String SamplingPluginAudioProcessor::getProgramName (int index) { juce::ignoreUnused (index); return {}; }
void SamplingPluginAudioProcessor::changeProgramName (int index, const juce::String& newName) { juce::ignoreUnused (index, newName); }

void SamplingPluginAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    hostSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;
    voiceEngine.prepare (hostSampleRate);
    referenceSine.prepare (hostSampleRate);
    globalVarispeed.prepare (hostSampleRate, 2, samplesPerBlock);
    globalSpectral.prepare (hostSampleRate, 2, samplesPerBlock);
    midiCollector.reset (hostSampleRate);
}

void SamplingPluginAudioProcessor::releaseResources()
{
    voiceEngine.reset();
    globalVarispeed.reset();
    globalSpectral.reset();
    referenceSine.setActive (false);
    sourcePlaying.store (false, std::memory_order_release);
}

bool SamplingPluginAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SamplingPluginAudioProcessor::renderSourceTransport (juce::AudioBuffer<float>& buffer,
                                                          const AudioSnapshot* snapshot) noexcept
{
    if (! sourcePlaying.load (std::memory_order_acquire) || snapshot == nullptr
        || snapshot->appMode != AppMode::Sampler || snapshot->sample == nullptr)
        return;

    const auto& src = snapshot->sample->buffer;
    const int srcLen = src.getNumSamples();
    const int srcCh = src.getNumChannels();
    if (srcLen <= 0 || srcCh <= 0)
        return;

    const int numOut = buffer.getNumSamples();
    const int outCh = buffer.getNumChannels();
    const double srRatio = (snapshot->sample->sourceSampleRate > 0.0 && hostSampleRate > 0.0)
                               ? (snapshot->sample->sourceSampleRate / hostSampleRate)
                               : 1.0;
    const double step = srRatio * std::clamp (static_cast<double> (snapshot->globalStretch.ratio), 0.25, 4.0);
    const bool loop = sourceLooping.load (std::memory_order_acquire);

    double pos = static_cast<double> (sourcePlayheadSample.load (std::memory_order_acquire));

    for (int i = 0; i < numOut; ++i)
    {
        if (pos >= static_cast<double> (srcLen))
        {
            if (loop)
                pos = 0.0;
            else
            {
                sourcePlaying.store (false, std::memory_order_release);
                pos = 0.0;
                break;
            }
        }

        const int idx = static_cast<int> (pos);
        for (int ch = 0; ch < outCh; ++ch)
            buffer.addSample (ch, i, src.getSample (ch < srcCh ? ch : 0, idx));

        pos += step;
    }

    sourcePlayheadSample.store (static_cast<int> (pos), std::memory_order_release);
    sourceReadPos = pos;
}

void SamplingPluginAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                 juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm())
            {
                if (*bpm > 0.0)
                    hostBpm.store (*bpm, std::memory_order_release);
            }
        }
    }

    midiCollector.removeNextBlockOfMessages (midiMessages, buffer.getNumSamples());

    // Inspect incoming MIDI CC / MMC SysEx for hardware transport buttons (Play/Stop/Loop/Record->Arm)
    // and log every CC so any controller-specific mapping can be confirmed instantly from diagnostics.log.
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isController())
        {
            const int cc = msg.getControllerNumber();
            const int val = msg.getControllerValue();
            DiagnosticsLog::instance().pushAudioEvent (LogCategory::Input, cc, val, static_cast<float> (msg.getChannel()));

            if (val > 0)
            {
                if (cc == 114) // Loop toggle (common transport CC)
                    pendingTransportCmd.fetch_or (kTransportLoopToggle, std::memory_order_release);
                else if (cc == 115 || cc == 116) // Stop
                    pendingTransportCmd.fetch_or (kTransportStop, std::memory_order_release);
                else if (cc == 117) // Play
                    pendingTransportCmd.fetch_or (kTransportPlay, std::memory_order_release);
                else if (cc == 118) // Record -> Arm / Live Slice
                    pendingTransportCmd.fetch_or (kTransportArmToggle, std::memory_order_release);
            }
        }
        else if (msg.isSysEx())
        {
            const auto* d = msg.getSysExData();
            const int sz = msg.getSysExDataSize();
            // Standard MIDI Machine Control (MMC): 7F <dev> 06 <cmd>
            if (sz >= 4 && d[0] == 0x7F && d[2] == 0x06)
            {
                const int cmd = d[3];
                DiagnosticsLog::instance().pushAudioEvent (LogCategory::Input, 1000 + cmd, sz, 0.0f);
                if (cmd == 0x01)      pendingTransportCmd.fetch_or (kTransportStop, std::memory_order_release);
                else if (cmd == 0x02 || cmd == 0x03) pendingTransportCmd.fetch_or (kTransportPlay, std::memory_order_release);
                else if (cmd == 0x06) pendingTransportCmd.fetch_or (kTransportArmToggle, std::memory_order_release);
            }
        }
    }

    if (stopAllVoicesRequested.exchange (false, std::memory_order_acq_rel))
    {
        voiceEngine.stopAllVoices();
        referenceSine.setActive (false);
    }

    const auto snapshot = sessionState.getAudioSnapshot();
    renderSourceTransport (buffer, snapshot.get());
    voiceEngine.handleMidi (midiMessages, snapshot.get());
    voiceEngine.renderAdd (buffer, 0, buffer.getNumSamples(), snapshot.get());
    referenceSine.renderAdd (buffer, 0, buffer.getNumSamples());
}

bool SamplingPluginAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* SamplingPluginAudioProcessor::createEditor()
{
    return new SamplingPluginAudioProcessorEditor (*this);
}

void SamplingPluginAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree root ("ChopperSession");
    root.setProperty ("version", 2, nullptr);
    root.setProperty ("appMode", static_cast<int> (sessionState.getAppMode()), nullptr);
    root.setProperty ("selectedDrumPad", sessionState.getSelectedDrumPadIndex(), nullptr);

    if (const auto sample = sessionState.getSample())
        root.setProperty ("samplePath", sample->file.getFullPathName(), nullptr);

    root.setProperty ("playbackMode", static_cast<int> (sessionState.getPlaybackMode()), nullptr);
    root.setProperty ("selectedChopId", static_cast<int> (sessionState.getSelectedChopId()), nullptr);

    const auto& st = sessionState.getGlobalStretch();
    root.setProperty ("stretchAlgo", static_cast<int> (st.algorithm), nullptr);
    root.setProperty ("stretchRatio", st.ratio, nullptr);
    root.setProperty ("stretchPitchSt", st.pitchSemitones, nullptr);
    root.setProperty ("sampleBpm", sessionState.getSampleBpm(), nullptr);
    root.setProperty ("velocitySensitive", sessionState.isVelocitySensitive(), nullptr);
    root.setProperty ("globalEndBehavior", static_cast<int> (sessionState.getGlobalEndBehavior()), nullptr);
    root.setProperty ("declickMode", static_cast<int> (sessionState.getDeclickMode()), nullptr);
    root.setProperty ("browserFolder", sessionState.getBrowserFolder(), nullptr);

    const auto& vc = sessionState.getInputViewConfig();
    root.setProperty ("inputViewMode", static_cast<int> (vc.mode), nullptr);
    root.setProperty ("midiKeyCount", vc.midiKeyCount, nullptr);
    root.setProperty ("baseOctave", vc.baseOctave, nullptr);

    juce::ValueTree chopsNode ("Chops");
    for (const auto& c : sessionState.getChops())
    {
        juce::ValueTree n ("Chop");
        n.setProperty ("id", static_cast<int> (c.id), nullptr);
        n.setProperty ("startSample", c.startSample, nullptr);
        n.setProperty ("endSample", c.endSample, nullptr);
        n.setProperty ("assignedNote", c.assignedNote, nullptr);
        n.setProperty ("gainDb", c.gainDb, nullptr);
        n.setProperty ("attackMs", c.adsr.attackMs, nullptr);
        n.setProperty ("decayMs", c.adsr.decayMs, nullptr);
        n.setProperty ("sustain", c.adsr.sustain, nullptr);
        n.setProperty ("releaseMs", c.adsr.releaseMs, nullptr);
        n.setProperty ("pitchSemitones", c.pitchSemitones, nullptr);
        n.setProperty ("reverse", c.reverse, nullptr);
        n.setProperty ("playbackBehavior", static_cast<int> (c.playbackBehavior), nullptr);
        n.setProperty ("endBehavior", static_cast<int> (c.endBehavior), nullptr);
        n.setProperty ("voiceMode", static_cast<int> (c.voiceMode), nullptr);
        chopsNode.appendChild (n, nullptr);
    }
    root.appendChild (chopsNode, nullptr);

    juce::ValueTree warpNode ("WarpMarkers");
    for (const auto& w : sessionState.getWarpMarkers())
    {
        juce::ValueTree n ("Marker");
        n.setProperty ("samplePos", w.samplePos, nullptr);
        n.setProperty ("beatPos", w.beatPos, nullptr);
        warpNode.appendChild (n, nullptr);
    }
    root.appendChild (warpNode, nullptr);

    juce::ValueTree drumsNode ("DrumPads");
    for (const auto& p : sessionState.getDrumPads())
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
        drumsNode.appendChild (n, nullptr);
    }
    root.appendChild (drumsNode, nullptr);

    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, destData);
}

void SamplingPluginAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;

    const auto root = juce::ValueTree::fromXml (*xml);
    if (! root.isValid() || (! root.hasType ("ChopperSession") && ! root.hasType ("SamplerSession")))
        return;

    sessionState.setAppMode (static_cast<AppMode> (static_cast<int> (root.getProperty ("appMode", 0))));
    sessionState.selectDrumPad (static_cast<int> (root.getProperty ("selectedDrumPad", 0)));
    sessionState.setPlaybackMode (static_cast<PlaybackMode> (static_cast<int> (root.getProperty ("playbackMode", 0))));

    StretchSettings st;
    st.algorithm = static_cast<StretchAlgorithm> (static_cast<int> (root.getProperty ("stretchAlgo", 1)));
    st.ratio = static_cast<float> (root.getProperty ("stretchRatio", 1.0));
    st.pitchSemitones = static_cast<float> (root.getProperty ("stretchPitchSt", 0.0));
    sessionState.setGlobalStretch (st);
    sessionState.setSampleBpm (static_cast<double> (root.getProperty ("sampleBpm", 120.0)));
    sessionState.setVelocitySensitive (static_cast<bool> (root.getProperty ("velocitySensitive", true)));
    sessionState.setGlobalEndBehavior (static_cast<ChopEndBehavior> (static_cast<uint8_t> (static_cast<int> (root.getProperty ("globalEndBehavior", 0)))));
    sessionState.setDeclickMode (static_cast<DeclickMode> (static_cast<uint8_t> (static_cast<int> (root.getProperty ("declickMode", 1)))));
    sessionState.setBrowserFolder (root.getProperty ("browserFolder").toString());

    InputViewConfig vc;
    vc.mode = static_cast<InputViewMode> (static_cast<int> (root.getProperty ("inputViewMode", 0)));
    vc.midiKeyCount = static_cast<int> (root.getProperty ("midiKeyCount", 25));
    vc.baseOctave = static_cast<int> (root.getProperty ("baseOctave", 2));
    sessionState.setInputViewConfig (vc);

    std::vector<Chop> restoredChops;
    if (const auto chopsNode = root.getChildWithName ("Chops"); chopsNode.isValid())
    {
        for (int i = 0; i < chopsNode.getNumChildren(); ++i)
        {
            const auto n = chopsNode.getChild (i);
            Chop c;
            c.id = static_cast<uint32_t> (static_cast<int> (n.getProperty ("id", 0)));
            c.startSample = static_cast<int> (n.getProperty ("startSample", 0));
            c.endSample = static_cast<int> (n.getProperty ("endSample", 0));
            c.assignedNote = static_cast<int> (n.getProperty ("assignedNote", 36));
            c.gainDb = static_cast<float> (n.getProperty ("gainDb", 0.0));
            c.adsr.attackMs = static_cast<float> (n.getProperty ("attackMs", 5.0));
            c.adsr.decayMs = static_cast<float> (n.getProperty ("decayMs", 120.0));
            c.adsr.sustain = static_cast<float> (n.getProperty ("sustain", 1.0));
            c.adsr.releaseMs = static_cast<float> (n.getProperty ("releaseMs", 40.0));
            c.pitchSemitones = static_cast<float> (n.getProperty ("pitchSemitones", 0.0));
            c.reverse = static_cast<bool> (n.getProperty ("reverse", false));
            c.playbackBehavior = static_cast<ChopPlaybackBehavior> (static_cast<int> (n.getProperty ("playbackBehavior", 1)));
            c.endBehavior = static_cast<ChopEndBehavior> (static_cast<uint8_t> (static_cast<int> (n.getProperty ("endBehavior", 0))));
            c.voiceMode = static_cast<VoiceMode> (static_cast<int> (n.getProperty ("voiceMode", 0)));
            restoredChops.push_back (c);
        }
    }

    std::vector<WarpMarker> restoredWarp;
    if (const auto warpNode = root.getChildWithName ("WarpMarkers"); warpNode.isValid())
    {
        for (int i = 0; i < warpNode.getNumChildren(); ++i)
        {
            const auto n = warpNode.getChild (i);
            restoredWarp.push_back ({ static_cast<double> (n.getProperty ("samplePos", 0.0)),
                                      static_cast<double> (n.getProperty ("beatPos", 0.0)) });
        }
    }

    if (! restoredChops.empty())
        sessionState.replaceAllChops (std::move (restoredChops), "Restore Session");
    if (! restoredWarp.empty())
        sessionState.setWarpMarkers (std::move (restoredWarp));

    const auto samplePath = root.getProperty ("samplePath").toString();
    if (samplePath.isNotEmpty())
        loadSampleFile (juce::File (samplePath), true);

    if (const auto drumsNode = root.getChildWithName ("DrumPads"); drumsNode.isValid())
    {
        for (int i = 0; i < drumsNode.getNumChildren(); ++i)
        {
            const auto n = drumsNode.getChild (i);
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
            sessionState.updateDrumPad (slot, p);

            if (! p.filePath.empty())
                loadDrumPadFile (slot, juce::File (juce::String (p.filePath)));
        }
    }
}

void SamplingPluginAudioProcessor::sendUiNoteOn (int midiNote, float velocity)
{
    auto msg = juce::MidiMessage::noteOn (1, juce::jlimit (0, 127, midiNote), juce::jlimit (0.05f, 1.0f, velocity));
    msg.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
    midiCollector.addMessageToQueue (msg);
}

void SamplingPluginAudioProcessor::sendUiNoteOff (int midiNote)
{
    auto msg = juce::MidiMessage::noteOff (1, juce::jlimit (0, 127, midiNote));
    msg.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
    midiCollector.addMessageToQueue (msg);
}

void SamplingPluginAudioProcessor::setSourcePlaying (bool playing) noexcept
{
    sourcePlaying.store (playing, std::memory_order_release);
    DiagnosticsLog::instance().pushAudioEvent (LogCategory::Transport, playing ? 1 : 0,
                                               sourcePlayheadSample.load (std::memory_order_relaxed), 0.0f);
}

void SamplingPluginAudioProcessor::setSourceLooping (bool looping) noexcept
{
    sourceLooping.store (looping, std::memory_order_release);
}

void SamplingPluginAudioProcessor::setSourcePlayheadSample (int samplePos) noexcept
{
    sourcePlayheadSample.store (juce::jmax (0, samplePos), std::memory_order_release);
}

void SamplingPluginAudioProcessor::stopSourcePlayback() noexcept
{
    sourcePlaying.store (false, std::memory_order_release);
    sourcePlayheadSample.store (0, std::memory_order_release);
    stopAllVoicesRequested.store (true, std::memory_order_release);
    referenceSine.setActive (false);
}

void SamplingPluginAudioProcessor::setReferenceSine (float freqHz, bool active) noexcept
{
    referenceSine.setFrequency (freqHz);
    referenceSine.setActive (active);
}

void SamplingPluginAudioProcessor::loadSampleFile (const juce::File& file, bool preserveExistingChops)
{
    const uint64_t requestGen = ++loadGeneration;
    keyDetector.cancelAll();
    spectrumAnalyzer.cancelAll();
    lastLoadError.clear();

    fileLoader.loadAsync (file, [this, requestGen, preserveExistingChops] (std::shared_ptr<const SampleAsset> asset, juce::String error)
    {
        if (requestGen != loadGeneration)
            return;

        if (asset == nullptr)
        {
            lastLoadError = error.isNotEmpty() ? error : "Could not load audio file.";
            notifyStateChanged();
            return;
        }

        lastLoadError.clear();
        detectedKeyLabel.clear();
        spectrumCache.reset();
        sourcePlayheadSample.store (0, std::memory_order_release);
        sourcePlaying.store (false, std::memory_order_release);
        keyStatus = HeaderBar::KeyStatus::Analyzing;

        DiagnosticsLog::instance().log (LogCategory::ChopState,
            "Loaded sample: " + asset->file.getFullPathName()
            + " (" + juce::String (asset->durationSeconds(), 2) + "s, "
            + juce::String (asset->sourceSampleRate, 0) + " Hz, "
            + juce::String (asset->numChannels()) + " ch)");

        const auto prevChops = sessionState.getChops();
        const auto prevWarp = sessionState.getWarpMarkers();
        sessionState.setSample (asset);

        if (preserveExistingChops && ! prevChops.empty())
            sessionState.replaceAllChops (prevChops, "Restore Chops");

        if (preserveExistingChops && ! prevWarp.empty())
        {
            sessionState.setWarpMarkers (prevWarp);
        }
        else if (asset->numSamples() > 0)
        {
            // Seed 12 inline beat markers (bars 1.1 – 3.4) as a starting manual grid.
            std::vector<WarpMarker> defaultGrid;
            for (int i = 0; i < 12; ++i)
            {
                const double pos = (static_cast<double> (i) / 12.0) * static_cast<double> (asset->numSamples());
                defaultGrid.push_back ({ pos, static_cast<double> (i) });
            }
            sessionState.setWarpMarkers (std::move (defaultGrid));
        }

        keyDetector.analyzeAsync (asset, requestGen, [this] (uint64_t finishedGen, KeyDetectionResult result)
        {
            if (finishedGen != loadGeneration)
                return;

            if (result.isValid)
            {
                detectedKeyLabel = result.keyLabel;
                keyStatus = HeaderBar::KeyStatus::Ready;
                DiagnosticsLog::instance().log (LogCategory::ChopState, "Detected key: " + result.keyLabel);
            }
            else
            {
                detectedKeyLabel.clear();
                keyStatus = HeaderBar::KeyStatus::Idle;
            }
            notifyStateChanged();
        });

        spectrumAnalyzer.analyzeAsync (asset, requestGen, [this] (uint64_t finishedGen, std::shared_ptr<const SpectrumCache> cache)
        {
            if (finishedGen != loadGeneration)
                return;

            spectrumCache = std::move (cache);
            notifyStateChanged();
        });
    });
}

void SamplingPluginAudioProcessor::loadDrumPadFile (int slotIndex, const juce::File& file)
{
    if (slotIndex < 0 || slotIndex >= kNumDrumPads)
        return;

    fileLoader.loadIndependentAsync (file, [this, slotIndex, file] (std::shared_ptr<const SampleAsset> asset, juce::String error)
    {
        if (asset == nullptr)
        {
            lastLoadError = "Drum pad " + juce::String (slotIndex + 1) + ": " + (error.isNotEmpty() ? error : "Could not load file.");
            DiagnosticsLog::instance().log (LogCategory::ChopState, lastLoadError + " | " + file.getFullPathName());
            notifyStateChanged();
            return;
        }

        lastLoadError.clear();
        sessionState.setDrumPadAsset (slotIndex, asset);
        DiagnosticsLog::instance().log (LogCategory::ChopState,
            "Drum pad " + juce::String (slotIndex + 1) + " loaded: " + asset->file.getFullPathName()
            + " (" + juce::String (asset->durationSeconds(), 2) + "s)");
    });
}

void SamplingPluginAudioProcessor::notifyStateChanged()
{
    if (onStateChanged)
        onStateChanged();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SamplingPluginAudioProcessor();
}
