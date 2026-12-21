#include "PluginEditor.h"
#include "util/DiagnosticsLog.h"
#include "workflows/SetSlicer.h"

namespace
{
constexpr int kInitialWidth  = 1280;
constexpr int kInitialHeight = 720;

const juce::Colour kBackgroundColour { 0xff16181d };
const juce::Colour kErrorColour      { 0xfff06a6a };

bool isSupportedAudioExtension (const juce::String& path)
{
    const auto ext = juce::File (path).getFileExtension().toLowerCase();
    return ext == ".wav" || ext == ".flac" || ext == ".mp3" || ext == ".aiff" || ext == ".aif";
}
} // namespace

SamplingPluginAudioProcessorEditor::SamplingPluginAudioProcessorEditor (SamplingPluginAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    addAndMakeVisible (headerBar);
    addAndMakeVisible (toolbar);
    addAndMakeVisible (emptyStateView);
    addChildComponent (timelineView);
    addChildComponent (spectrumView);
    addChildComponent (chopInspector);
    addChildComponent (midiPianoView);
    addChildComponent (qwertyView);

    addKeyListener (this);
    setWantsKeyboardFocus (true);

    // Attach our key listener to every major child panel so clicking buttons/timeline
    // never drops global shortcuts (Space, arrows, Ctrl+Z, etc.).
    for (auto* c : std::initializer_list<juce::Component*> {
             &headerBar, &toolbar, &emptyStateView, &timelineView,
             &spectrumView, &chopInspector, &midiPianoView, &qwertyView })
    {
        c->addKeyListener (this);
    }

    // Header callbacks
    headerBar.onUndoClicked = [this]() { audioProcessor.getSessionState().undo(); };
    headerBar.onRedoClicked = [this]() { audioProcessor.getSessionState().redo(); };
    headerBar.onInputViewModeChanged = [this] (InputViewMode mode)
    {
        auto cfg = audioProcessor.getSessionState().getInputViewConfig();
        cfg.mode = mode;
        audioProcessor.getSessionState().setInputViewConfig (cfg);
    };
    headerBar.onMidiKeyCountChanged = [this] (int count)
    {
        auto cfg = audioProcessor.getSessionState().getInputViewConfig();
        cfg.midiKeyCount = count;
        cfg.baseOctave = (count == 25) ? 2 : (count == 49 ? 1 : 0);
        audioProcessor.getSessionState().setInputViewConfig (cfg);
    };
    headerBar.onSpectrumToggled = [this] (bool open)
    {
        spectrumOpen = open;
        resized();
        syncFromProcessor();
    };
    headerBar.onLoadFileClicked = [this]()
    {
        auto& state = audioProcessor.getSessionState();
        const auto lastDir = state.getBrowserFolder();
        const juce::File startDir = (lastDir.isNotEmpty() && juce::File (lastDir).isDirectory())
                                        ? juce::File (lastDir)
                                        : juce::File::getSpecialLocation (juce::File::userMusicDirectory);

        fileChooser = std::make_unique<juce::FileChooser> (
            "Select Audio Sample",
            startDir,
            "*.wav;*.flac;*.mp3;*.aiff;*.aif");

        fileChooser->launchAsync (juce::FileBrowserComponent::openMode
                                      | juce::FileBrowserComponent::canSelectFiles,
                                  [this] (const juce::FileChooser& chooser)
        {
            const auto chosen = chooser.getResult();
            if (! chosen.existsAsFile())
                return;

            audioProcessor.getSessionState().setBrowserFolder (chosen.getParentDirectory().getFullPathName());
            audioProcessor.loadSampleFile (chosen);
            DiagnosticsLog::instance().log (LogCategory::Ui, "OS Picker load sample: " + chosen.getFileName());
        });
    };

    // Toolbar callbacks
    toolbar.onPlaybackModeChanged = [this] (PlaybackMode mode)
    {
        if (mode == PlaybackMode::Keyboard && armedLiveSlice)
        {
            armedLiveSlice = false;
            liveSlice.reset();
            toolbar.setArmed (false);
            timelineView.setArmed (false);
            qwertyView.setArmed (false);
            DiagnosticsLog::instance().log (LogCategory::Ui, "Auto-disarmed Live Slice (entered Keyboard Mode)");
        }

        DiagnosticsLog::instance().log (LogCategory::Ui,
            mode == PlaybackMode::Keyboard ? "Mode -> Keyboard" : "Mode -> Chop");
        audioProcessor.getSessionState().setPlaybackMode (mode);
    };
    toolbar.onArmedToggled = [this] (bool armed)
    {
        armedLiveSlice = armed;
        liveSlice.reset();
        timelineView.setArmed (armed);
        qwertyView.setArmed (armed);
        DiagnosticsLog::instance().log (LogCategory::Ui, armed ? "Live Slice ARMED" : "Live Slice DISARMED");
    };
    toolbar.onSetSlicerClicked = [this]()
    {
        const auto sample = audioProcessor.getCurrentSample();
        if (sample == nullptr || sample->numSamples() <= 0)
            return;

        const double bpm = audioProcessor.getSessionState().getSampleBpm();
        juce::PopupMenu menu;
        menu.addSectionHeader ("By Bar / Beat (" + juce::String (bpm, 1) + " BPM)");
        menu.addItem (101, "Per 2 Bars (8 beats)");
        menu.addItem (102, "Per Bar (4 beats)");
        menu.addItem (103, "Per 1/2 Bar (2 beats)");
        menu.addItem (104, "Per Beat (1 beat)");
        menu.addItem (105, "Per 1/2 Beat (1/8 note)");
        menu.addItem (106, "Per 1/4 Beat (1/16 note)");
        menu.addSeparator();
        menu.addSectionHeader ("Equal Count (Ignore BPM)");
        menu.addItem (4,  "4 equal chops (C2+)");
        menu.addItem (8,  "8 equal chops (C2+)");
        menu.addItem (16, "16 equal chops (C2+)");
        menu.addItem (32, "32 equal chops (C2+)");
        menu.showMenuAsync (juce::PopupMenu::Options{},
                            [safeThis = juce::Component::SafePointer<SamplingPluginAudioProcessorEditor> (this)] (int result)
        {
            if (safeThis == nullptr || result <= 0)
                return;

            const auto s = safeThis->audioProcessor.getCurrentSample();
            if (s == nullptr)
                return;

            auto& state = safeThis->audioProcessor.getSessionState();
            const double curBpm = state.getSampleBpm();
            std::vector<Chop> chops;
            juce::String label;

            if (result >= 101 && result <= 106)
            {
                double beats = 4.0;
                switch (result)
                {
                    case 101: beats = 8.0;  label = "Set Slicer (2 Bars)"; break;
                    case 102: beats = 4.0;  label = "Set Slicer (1 Bar)";  break;
                    case 103: beats = 2.0;  label = "Set Slicer (1/2 Bar)"; break;
                    case 104: beats = 1.0;  label = "Set Slicer (1 Beat)"; break;
                    case 105: beats = 0.5;  label = "Set Slicer (1/8)";    break;
                    case 106: beats = 0.25; label = "Set Slicer (1/16)";   break;
                }
                chops = SetSlicer::sliceByBeats (s->numSamples(), s->sourceSampleRate, curBpm, beats, 0, 36);
            }
            else
            {
                chops = SetSlicer::sliceEqual (s->numSamples(), 0, s->numSamples(), result, 36);
                label = "Set Slicer (" + juce::String (result) + " equal)";
            }

            if (! chops.empty())
            {
                state.replaceAllChops (chops, label);
                DiagnosticsLog::instance().log (LogCategory::ChopState,
                    label + " | bpm=" + juce::String (curBpm, 1) + " | chops=" + juce::String (static_cast<int> (chops.size())));
            }
        });
    };
    toolbar.onWarpLockToggled = [this] (bool locked)
    {
        warpLocked = locked;
        timelineView.setWarpLocked (locked);
        DiagnosticsLog::instance().log (LogCategory::Ui, locked ? "Warp Lock ON" : "Warp Lock OFF");
    };
    toolbar.onVelocitySensitiveToggled = [this] (bool enabled)
    {
        audioProcessor.getSessionState().setVelocitySensitive (enabled);
        DiagnosticsLog::instance().log (LogCategory::Ui, enabled ? "Velocity Sensitivity -> ON" : "Velocity Sensitivity -> OFF (Constant)");
    };
    toolbar.onPlayClicked = [this]()
    {
        audioProcessor.setSourcePlaying (true);
        toolbar.setPlaying (true);
    };
    toolbar.onStopClicked = [this]()
    {
        audioProcessor.stopSourcePlayback();
        toolbar.setPlaying (false);
    };
    toolbar.onLoopToggled = [this] (bool looping)
    {
        audioProcessor.setSourceLooping (looping);
        toolbar.setLooping (looping);
    };
    toolbar.onStretchAlgorithmChanged = [this] (StretchAlgorithm algo)
    {
        auto st = audioProcessor.getSessionState().getGlobalStretch();
        st.algorithm = algo;
        audioProcessor.getSessionState().setGlobalStretch (st);
        DiagnosticsLog::instance().log (LogCategory::Ui,
            algo == StretchAlgorithm::Spectral ? "Stretch -> Spectral (length-preserving)" : "Stretch -> Varispeed");
    };
    toolbar.onGlobalPitchChanged = [this] (float semitones)
    {
        auto st = audioProcessor.getSessionState().getGlobalStretch();
        st.pitchSemitones = semitones;
        audioProcessor.getSessionState().setGlobalStretch (st);
        DiagnosticsLog::instance().log (LogCategory::Ui, "Global Pitch -> " + juce::String (semitones, 0) + " st");
    };
    toolbar.onSampleBpmChanged = [this] (double bpm)
    {
        audioProcessor.getSessionState().setSampleBpm (bpm);
        DiagnosticsLog::instance().log (LogCategory::Ui, "Sample BPM -> " + juce::String (bpm, 1));
    };
    toolbar.onSyncToDawClicked = [this]()
    {
        const double dawBpm = audioProcessor.getHostBpm();
        const double sampleBpm = audioProcessor.getSessionState().getSampleBpm();
        if (dawBpm <= 0.0 || sampleBpm <= 0.0)
            return;

        auto st = audioProcessor.getSessionState().getGlobalStretch();
        st.ratio = juce::jlimit (0.25f, 4.0f, static_cast<float> (dawBpm / sampleBpm));
        audioProcessor.getSessionState().setGlobalStretch (st);
        DiagnosticsLog::instance().log (LogCategory::Ui,
            "Tempo Sync -> DAW=" + juce::String (dawBpm, 1)
            + " / Sample=" + juce::String (sampleBpm, 1)
            + " => ratio=" + juce::String (st.ratio, 3) + "x");
    };

    // Timeline interactions (editor chopping + inline warp markers)
    timelineView.onChopSelected = [this] (uint32_t chopId)
    {
        audioProcessor.getSessionState().selectChop (chopId);
    };
    timelineView.onAddChopAtSample = [this] (int samplePos)
    {
        auto& state = audioProcessor.getSessionState();
        const auto sample = state.getSample();
        if (sample == nullptr)
            return;

        // Assign next unused chromatic note starting from C2 (36)
        int note = 36;
        for (int candidate = 36; candidate <= 96; ++candidate)
        {
            if (state.findChopByNote (candidate) == nullptr)
            {
                note = candidate;
                break;
            }
        }
        state.addChop (samplePos, sample->numSamples(), note);
    };
    timelineView.onChopTrimmed = [this] (uint32_t chopId, int newStart, int newEnd)
    {
        auto& state = audioProcessor.getSessionState();
        if (const auto* existing = state.findChopById (chopId))
        {
            Chop updated = *existing;
            updated.startSample = newStart;
            updated.endSample = newEnd;
            state.updateChop (updated);
        }
    };
    timelineView.onWarpMarkersChanged = [this] (const std::vector<WarpMarker>& markers)
    {
        audioProcessor.getSessionState().setWarpMarkers (markers);
    };
    timelineView.onPlayheadScrubbed = [this] (int samplePos)
    {
        audioProcessor.setSourcePlayheadSample (samplePos);
    };

    // Empty state file chooser
    emptyStateView.onFileSelected = [this] (const juce::File& file)
    {
        audioProcessor.loadSampleFile (file);
    };

    // Chop inspector: shaping & playback settings apply globally across ALL chops
    chopInspector.onChopEdited = [this] (const Chop& updated)
    {
        audioProcessor.getSessionState().applyChopSettingsToAll (updated);
    };
    chopInspector.onGlobalEndBehaviorChanged = [this] (ChopEndBehavior behavior)
    {
        audioProcessor.getSessionState().setGlobalEndBehavior (behavior);
        DiagnosticsLog::instance().log (LogCategory::Ui,
            behavior == ChopEndBehavior::PlayThrough
                ? "End Behavior (ALL) -> Play Thru"
                : "End Behavior (ALL) -> Region");
    };
    chopInspector.onDeclickModeChanged = [this] (DeclickMode mode)
    {
        audioProcessor.getSessionState().setDeclickMode (mode);
        DiagnosticsLog::instance().log (LogCategory::Ui,
            mode == DeclickMode::Off ? "Declick -> Off"
            : mode == DeclickMode::Soft ? "Declick -> Soft"
                                        : "Declick -> Smooth");
    };
    chopInspector.onLearnKeyToggled = [this] (bool active)
    {
        learnKeyMode = active;
        midiPianoView.setLearnMode (active);
    };

    // Adaptive MIDI piano & QWERTY views
    midiPianoView.onNoteOn = [this] (int note) { handleNoteOnInput (note); };
    midiPianoView.onNoteOff = [this] (int note) { handleNoteOffInput (note); };
    midiPianoView.onKeyClickedForLearn = [this] (int note)
    {
        auto& state = audioProcessor.getSessionState();
        if (const auto* sel = state.getSelectedChop())
            state.remapChopToNote (sel->id, note);
        learnKeyMode = false;
        midiPianoView.setLearnMode (false);
        chopInspector.setLearnActive (false);
    };

    qwertyView.onNoteOn = [this] (int note) { handleNoteOnInput (note); };
    qwertyView.onNoteOff = [this] (int note) { handleNoteOffInput (note); };

    // Spectrum Inspector reference sine audition
    spectrumView.onReferenceSineChanged = [this] (float freqHz, bool active)
    {
        audioProcessor.setReferenceSine (freqHz, active);
    };

    audioProcessor.onStateChanged = [safeThis = juce::Component::SafePointer<SamplingPluginAudioProcessorEditor> (this)]()
    {
        if (safeThis != nullptr)
            safeThis->syncFromProcessor();
    };

    syncFromProcessor();
    startTimerHz (30);

    setResizable (true, true);
    setResizeLimits (900, 560, 2560, 1440);
    setSize (kInitialWidth, kInitialHeight);
}

SamplingPluginAudioProcessorEditor::~SamplingPluginAudioProcessorEditor()
{
    stopTimer();
    for (auto* c : std::initializer_list<juce::Component*> {
             &headerBar, &toolbar, &emptyStateView, &timelineView,
             &spectrumView, &chopInspector, &midiPianoView, &qwertyView })
    {
        c->removeKeyListener (this);
    }
    removeKeyListener (this);
    audioProcessor.setReferenceSine (44.0f, false);
    audioProcessor.onStateChanged = nullptr;
}

void SamplingPluginAudioProcessorEditor::handleNoteOnInput (int midiNote)
{
    midiPianoView.setNoteActive (midiNote, true);
    qwertyView.setNoteActive (midiNote, true);

    if (armedLiveSlice)
    {
        auto& state = audioProcessor.getSessionState();
        if (const auto sample = state.getSample())
        {
            const int ph = audioProcessor.getSourcePlayheadSample();
            const auto updated = liveSlice.handleNoteOn (state.getChops(),
                                                         midiNote,
                                                         ph,
                                                         sample->numSamples());
            if (liveSlice.getMode() == LiveSliceController::Mode::TapToStart)
            {
                state.replaceAllChops (updated, "Live Slice");
                DiagnosticsLog::instance().log (LogCategory::ChopState,
                    "Live Slice DROP (Tap) | note=" + juce::String (midiNote)
                    + " | sample=" + juce::String (ph)
                    + " | totalChops=" + juce::String (static_cast<int> (updated.size())));
            }
            else
            {
                DiagnosticsLog::instance().log (LogCategory::ChopState,
                    "Live Slice HOLD start | note=" + juce::String (midiNote)
                    + " | sample=" + juce::String (ph));
            }
        }
        return;
    }

    audioProcessor.sendUiNoteOn (midiNote);
}

void SamplingPluginAudioProcessorEditor::handleNoteOffInput (int midiNote)
{
    midiPianoView.setNoteActive (midiNote, false);
    qwertyView.setNoteActive (midiNote, false);

    if (armedLiveSlice)
    {
        auto& state = audioProcessor.getSessionState();
        if (const auto sample = state.getSample())
        {
            if (auto updated = liveSlice.handleNoteOff (state.getChops(),
                                                        midiNote,
                                                        audioProcessor.getSourcePlayheadSample(),
                                                        sample->numSamples()))
            {
                state.replaceAllChops (*updated, "Live Slice");
            }
        }
        return;
    }

    audioProcessor.sendUiNoteOff (midiNote);
}

void SamplingPluginAudioProcessorEditor::timerCallback()
{
    DiagnosticsLog::instance().flushAudioEvents();

    const uint32_t hwCmd = audioProcessor.consumePendingTransportCommands();
    if (hwCmd != 0u)
    {
        if (hwCmd & SamplingPluginAudioProcessor::kTransportStop)
        {
            audioProcessor.stopSourcePlayback();
            toolbar.setPlaying (false);
            DiagnosticsLog::instance().log (LogCategory::Input, "HW Transport -> Stop");
        }
        else if (hwCmd & SamplingPluginAudioProcessor::kTransportPlay)
        {
            if (audioProcessor.isSourcePlaying())
            {
                audioProcessor.stopSourcePlayback();
                toolbar.setPlaying (false);
                DiagnosticsLog::instance().log (LogCategory::Input, "HW Transport -> Stop (toggle)");
            }
            else
            {
                audioProcessor.setSourcePlaying (true);
                toolbar.setPlaying (true);
                DiagnosticsLog::instance().log (LogCategory::Input, "HW Transport -> Play");
            }
        }
        if (hwCmd & SamplingPluginAudioProcessor::kTransportLoopToggle)
        {
            const bool nextLoop = ! audioProcessor.isSourceLooping();
            audioProcessor.setSourceLooping (nextLoop);
            toolbar.setLooping (nextLoop);
            DiagnosticsLog::instance().log (LogCategory::Input, nextLoop ? "HW Transport -> Loop ON" : "HW Transport -> Loop OFF");
        }
        if (hwCmd & SamplingPluginAudioProcessor::kTransportArmToggle)
        {
            armedLiveSlice = ! armedLiveSlice;
            liveSlice.reset();
            toolbar.setArmed (armedLiveSlice);
            timelineView.setArmed (armedLiveSlice);
            qwertyView.setArmed (armedLiveSlice);
            DiagnosticsLog::instance().log (LogCategory::Input, armedLiveSlice ? "HW Record -> Live Slice ARMED" : "HW Record -> Live Slice DISARMED");
        }
    }

    const auto sample = audioProcessor.getCurrentSample();
    toolbar.setHostBpm (audioProcessor.getHostBpm());
    if (sample == nullptr || sample->numSamples() <= 0)
        return;

    const int ph = audioProcessor.getSourcePlayheadSample();
    const int activeSample = audioProcessor.getActiveChopPlayhead();
    const int spectrumSample = (activeSample >= 0) ? activeSample : ph;
    timelineView.setPlayheadSample (ph);
    timelineView.setActiveChop (audioProcessor.getActiveChopId(), activeSample);
    spectrumView.setPlayheadFraction (static_cast<float> (spectrumSample) / static_cast<float> (sample->numSamples()));
    toolbar.setPlaying (audioProcessor.isSourcePlaying());
}

void SamplingPluginAudioProcessorEditor::syncFromProcessor()
{
    auto& state = audioProcessor.getSessionState();
    const auto sample = state.getSample();
    const bool hasSample = (sample != nullptr);
    const auto& viewCfg = state.getInputViewConfig();

    headerBar.setFileName (hasSample ? sample->file.getFileName() : juce::String {});
    headerBar.setKeyStatus (audioProcessor.getKeyStatus(), audioProcessor.getDetectedKeyLabel());
    headerBar.setUndoRedoEnabled (state.canUndo(), state.canRedo());
    headerBar.setInputViewConfig (viewCfg);
    headerBar.setSpectrumOpen (spectrumOpen);

    toolbar.setPlaybackMode (state.getPlaybackMode());
    toolbar.setArmed (armedLiveSlice);
    toolbar.setStretchSettings (state.getGlobalStretch());
    toolbar.setSampleBpm (state.getSampleBpm());
    toolbar.setVelocitySensitive (state.isVelocitySensitive());
    toolbar.setPlaying (audioProcessor.isSourcePlaying());
    toolbar.setLooping (audioProcessor.isSourceLooping());

    emptyStateView.setVisible (! hasSample);
    emptyStateView.setErrorMessage (hasSample ? juce::String {} : audioProcessor.getLastLoadError());

    timelineView.setVisible (hasSample);
    timelineView.setSample (sample);
    timelineView.setChops (state.getChops(), state.getSelectedChopId());
    timelineView.setWarpMarkers (state.getWarpMarkers());
    timelineView.setWarpLocked (warpLocked);
    timelineView.setArmed (armedLiveSlice);

    spectrumView.setVisible (hasSample && spectrumOpen);
    spectrumView.setSpectrumCache (audioProcessor.getSpectrumCache());

    chopInspector.setVisible (hasSample && ! spectrumOpen);
    chopInspector.setGlobalEndBehavior (state.getGlobalEndBehavior());
    chopInspector.setDeclickMode (state.getDeclickMode());
    chopInspector.setChop (state.getSelectedChop(),
                           hasSample ? sample->sourceSampleRate : 44100.0,
                           state.getPlaybackMode());

    const bool isQwerty = (viewCfg.mode == InputViewMode::Qwerty);
    midiPianoView.setVisible (hasSample && ! isQwerty);
    midiPianoView.setConfig (viewCfg);
    midiPianoView.setChops (state.getChops(), state.getSelectedChopId(), state.getPlaybackMode());

    qwertyView.setVisible (hasSample && isQwerty);
    qwertyView.setChops (state.getChops(), state.getSelectedChopId(), state.getPlaybackMode());

    resized();
    repaint();
}

void SamplingPluginAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBackgroundColour);

    if (audioProcessor.getCurrentSample() != nullptr)
    {
        const auto err = audioProcessor.getLastLoadError();
        if (err.isNotEmpty())
        {
            g.setColour (kErrorColour);
            g.setFont (juce::Font (juce::FontOptions (12.0f)));
            g.drawText (err, getLocalBounds().removeFromBottom (22), juce::Justification::centred, true);
        }
    }
}

void SamplingPluginAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    headerBar.setBounds (bounds.removeFromTop (HeaderBar::preferredHeight));
    toolbar.setBounds (bounds.removeFromTop (Toolbar::preferredHeight));
    emptyStateView.setBounds (bounds);

    const bool isQwerty = (audioProcessor.getSessionState().getInputViewConfig().mode == InputViewMode::Qwerty);
    const int kbdHeight = isQwerty ? 172 : 154;

    auto kbdArea = bounds.removeFromBottom (kbdHeight).reduced (16, 8);
    midiPianoView.setBounds (kbdArea);
    qwertyView.setBounds (kbdArea);

    if (spectrumOpen)
        spectrumView.setBounds (bounds.removeFromBottom (SpectrumInspectorView::preferredHeight).reduced (16, 6));
    else
        chopInspector.setBounds (bounds.removeFromBottom (ChopInspectorStrip::preferredHeight).reduced (16, 6));

    timelineView.setBounds (bounds.reduced (16, 8));
}

bool SamplingPluginAudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (isSupportedAudioExtension (f))
            return true;
    return false;
}

void SamplingPluginAudioProcessorEditor::fileDragEnter (const juce::StringArray& files, int, int)
{
    if (isInterestedInFileDrag (files))
        emptyStateView.setDragOver (true);
}

void SamplingPluginAudioProcessorEditor::fileDragExit (const juce::StringArray&)
{
    emptyStateView.setDragOver (false);
}

void SamplingPluginAudioProcessorEditor::filesDropped (const juce::StringArray& files, int, int)
{
    emptyStateView.setDragOver (false);
    for (const auto& f : files)
    {
        if (isSupportedAudioExtension (f))
        {
            audioProcessor.loadSampleFile (juce::File (f));
            return;
        }
    }
    emptyStateView.setErrorMessage ("Unsupported audio file format.");
}

bool SamplingPluginAudioProcessorEditor::keyPressed (const juce::KeyPress& key, juce::Component* originatingComponent)
{
    // Never hijack typing when a TextEditor (e.g., Drum Pad Rename / BPM box) has focus
    if (dynamic_cast<juce::TextEditor*> (originatingComponent) != nullptr)
        return false;

    const auto mods = key.getModifiers();
    const int code = key.getKeyCode();

    // Global shortcuts (safe in both MIDI Piano & QWERTY modes)
    if (code == juce::KeyPress::spaceKey)
    {
        if (audioProcessor.isSourcePlaying())
        {
            audioProcessor.stopSourcePlayback();
            toolbar.setPlaying (false);
            DiagnosticsLog::instance().log (LogCategory::Input, "Keybind Space -> Stop (All Voices + Reset)");
        }
        else
        {
            audioProcessor.setSourcePlaying (true);
            toolbar.setPlaying (true);
            DiagnosticsLog::instance().log (LogCategory::Input, "Keybind Space -> Play");
        }
        return true;
    }

    if (code == juce::KeyPress::returnKey)
    {
        audioProcessor.stopSourcePlayback();
        toolbar.setPlaying (false);
        DiagnosticsLog::instance().log (LogCategory::Input, "Keybind Enter -> Stop/Reset");
        return true;
    }

    if (mods.isCommandDown() && (code == 'Z' || code == 'z'))
    {
        if (mods.isShiftDown())
            audioProcessor.getSessionState().redo();
        else
            audioProcessor.getSessionState().undo();
        DiagnosticsLog::instance().log (LogCategory::Input, mods.isShiftDown() ? "Keybind Ctrl+Shift+Z -> Redo" : "Keybind Ctrl+Z -> Undo");
        return true;
    }

    if (mods.isCommandDown() && (code == 'Y' || code == 'y'))
    {
        audioProcessor.getSessionState().redo();
        DiagnosticsLog::instance().log (LogCategory::Input, "Keybind Ctrl+Y -> Redo");
        return true;
    }

    if (mods.isCommandDown() && (code == 'L' || code == 'l'))
    {
        const bool nextLoop = ! audioProcessor.isSourceLooping();
        audioProcessor.setSourceLooping (nextLoop);
        toolbar.setLooping (nextLoop);
        DiagnosticsLog::instance().log (LogCategory::Input, nextLoop ? "Keybind Ctrl+L -> Loop ON" : "Keybind Ctrl+L -> Loop OFF");
        return true;
    }

    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)
    {
        auto& state = audioProcessor.getSessionState();
        if (const auto* sel = state.getSelectedChop())
        {
            const uint32_t delId = sel->id;
            state.deleteChop (delId);
            DiagnosticsLog::instance().log (LogCategory::Input, "Keybind Delete -> chopId=" + juce::String (delId));
            return true;
        }
        return false;
    }

    if (code == juce::KeyPress::tabKey)
    {
        auto& state = audioProcessor.getSessionState();
        const auto next = (state.getPlaybackMode() == PlaybackMode::Chop)
                              ? PlaybackMode::Keyboard
                              : PlaybackMode::Chop;
        if (next == PlaybackMode::Keyboard && armedLiveSlice)
        {
            armedLiveSlice = false;
            liveSlice.reset();
            toolbar.setArmed (false);
            timelineView.setArmed (false);
            qwertyView.setArmed (false);
            DiagnosticsLog::instance().log (LogCategory::Ui, "Auto-disarmed Live Slice (Tab -> Keyboard Mode)");
        }
        state.setPlaybackMode (next);
        DiagnosticsLog::instance().log (LogCategory::Input, next == PlaybackMode::Keyboard ? "Keybind Tab -> Keyboard Mode" : "Keybind Tab -> Chop Mode");
        return true;
    }

    // Playhead scrubbing: Left / Right Arrow (Shift = fine 0.05s, Ctrl = jump 2.0s, default = 0.5s)
    if (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey)
    {
        if (const auto sample = audioProcessor.getCurrentSample())
        {
            const double sec = mods.isShiftDown() ? 0.05 : (mods.isCommandDown() ? 2.0 : 0.5);
            const int delta = static_cast<int> (std::llround (sec * sample->sourceSampleRate));
            const int dir = (code == juce::KeyPress::rightKey) ? 1 : -1;
            const int nextPos = juce::jlimit (0, sample->numSamples(), audioProcessor.getSourcePlayheadSample() + dir * delta);
            audioProcessor.setSourcePlayheadSample (nextPos);
            timelineView.setPlayheadSample (nextPos);
            DiagnosticsLog::instance().log (LogCategory::Input,
                juce::String (dir > 0 ? "Keybind Right -> " : "Keybind Left -> ") + "sample=" + juce::String (nextPos));
            return true;
        }
        return false;
    }

    if (code == juce::KeyPress::homeKey)
    {
        audioProcessor.setSourcePlayheadSample (0);
        timelineView.setPlayheadSample (0);
        DiagnosticsLog::instance().log (LogCategory::Input, "Keybind Home -> sample=0");
        return true;
    }

    if (code == juce::KeyPress::endKey)
    {
        if (const auto sample = audioProcessor.getCurrentSample())
        {
            audioProcessor.setSourcePlayheadSample (sample->numSamples());
            timelineView.setPlayheadSample (sample->numSamples());
            DiagnosticsLog::instance().log (LogCategory::Input, "Keybind End -> sample=" + juce::String (sample->numSamples()));
            return true;
        }
        return false;
    }

    // Select previous / next chop: Up / Down Arrow or [ / ]
    if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey || code == '[' || code == ']')
    {
        auto& state = audioProcessor.getSessionState();
        const auto& list = state.getChops();
        if (! list.empty())
        {
            const uint32_t curId = state.getSelectedChopId();
            int idx = 0;
            for (int i = 0; i < static_cast<int> (list.size()); ++i)
                if (list[static_cast<size_t> (i)].id == curId) { idx = i; break; }

            const bool goNext = (code == juce::KeyPress::downKey || code == ']');
            const int nextIdx = juce::jlimit (0, static_cast<int> (list.size()) - 1, idx + (goNext ? 1 : -1));
            state.selectChop (list[static_cast<size_t> (nextIdx)].id);
            DiagnosticsLog::instance().log (LogCategory::Input,
                juce::String (goNext ? "Keybind NextChop -> id=" : "Keybind PrevChop -> id=") + juce::String (list[static_cast<size_t> (nextIdx)].id));
            return true;
        }
        return false;
    }

    // Timeline zoom: + / = (in), - (out), Ctrl+0 (reset)
    if (code == '+' || code == '=')
    {
        timelineView.zoomIn();
        DiagnosticsLog::instance().log (LogCategory::Input, "Keybind + -> Zoom In");
        return true;
    }

    if (code == '-' || code == '_')
    {
        timelineView.zoomOut();
        DiagnosticsLog::instance().log (LogCategory::Input, "Keybind - -> Zoom Out");
        return true;
    }

    if (mods.isCommandDown() && code == '0')
    {
        timelineView.resetZoom();
        DiagnosticsLog::instance().log (LogCategory::Input, "Keybind Ctrl+0 -> Reset Zoom");
        return true;
    }

    // Drop / split chop at playhead: Ctrl+B
    if (mods.isCommandDown() && (code == 'B' || code == 'b'))
    {
        if (const auto sample = audioProcessor.getCurrentSample())
        {
            const int ph = audioProcessor.getSourcePlayheadSample();
            if (timelineView.onAddChopAtSample)
                timelineView.onAddChopAtSample (ph);
            DiagnosticsLog::instance().log (LogCategory::Input, "Keybind Ctrl+B -> Add Chop @ " + juce::String (ph));
            return true;
        }
        return false;
    }

    // Toggle Arm / Live Slice: Ctrl+R
    if (mods.isCommandDown() && (code == 'R' || code == 'r'))
    {
        armedLiveSlice = ! armedLiveSlice;
        liveSlice.reset();
        toolbar.setArmed (armedLiveSlice);
        timelineView.setArmed (armedLiveSlice);
        qwertyView.setArmed (armedLiveSlice);
        DiagnosticsLog::instance().log (LogCategory::Input, armedLiveSlice ? "Keybind Ctrl+R -> Live Slice ARMED" : "Keybind Ctrl+R -> Live Slice DISARMED");
        return true;
    }

    // Open Set Slicer menu: Ctrl+G
    if (mods.isCommandDown() && (code == 'G' || code == 'g'))
    {
        if (toolbar.onSetSlicerClicked)
            toolbar.onSetSlicerClicked();
        DiagnosticsLog::instance().log (LogCategory::Input, "Keybind Ctrl+G -> Set Slicer");
        return true;
    }

    // Disarm / Cancel learn mode: Escape
    if (code == juce::KeyPress::escapeKey)
    {
        bool didCancel = false;
        if (armedLiveSlice)
        {
            armedLiveSlice = false;
            liveSlice.reset();
            toolbar.setArmed (false);
            timelineView.setArmed (false);
            qwertyView.setArmed (false);
            didCancel = true;
        }
        if (learnKeyMode)
        {
            learnKeyMode = false;
            midiPianoView.setLearnMode (false);
            chopInspector.setLearnActive (false);
            didCancel = true;
        }
        if (didCancel)
            DiagnosticsLog::instance().log (LogCategory::Input, "Keybind Esc -> Cancelled Arm/Learn");
        return didCancel;
    }

    if (audioProcessor.getSessionState().getInputViewConfig().mode == InputViewMode::Qwerty)
    {
        const bool handled = qwertyView.handleKeyDown (key);
        DiagnosticsLog::instance().log (LogCategory::Input, "QWERTY key=" + key.getTextDescription() + (handled ? " [handled]" : " [ignored]"));
        return handled;
    }

    return false;
}

bool SamplingPluginAudioProcessorEditor::keyStateChanged (bool isKeyDown, juce::Component*)
{
    if (! isKeyDown && audioProcessor.getSessionState().getInputViewConfig().mode == InputViewMode::Qwerty)
    {
        // Release any mapped piano-row keys that are no longer held down
        static constexpr int kQwertyCodes[] = {
            'A','S','D','F','G','H','J','K','L',';',
            'W','E','T','Y','U','O','P'
        };
        bool anyHandled = false;
        for (int kc : kQwertyCodes)
        {
            if (! juce::KeyPress::isKeyCurrentlyDown (kc))
                anyHandled = qwertyView.handleKeyUp (kc) || anyHandled;
        }
        return anyHandled;
    }
    return false;
}
