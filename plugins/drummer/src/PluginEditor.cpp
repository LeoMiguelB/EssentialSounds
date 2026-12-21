#include "PluginEditor.h"
#include "util/DiagnosticsLog.h"

namespace
{
const juce::Colour kBg { 0xff16181d };
}

DrummerAudioProcessorEditor::DrummerAudioProcessorEditor (DrummerAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    addAndMakeVisible (headerBar);
    addAndMakeVisible (drumGridView);
    addAndMakeVisible (drumPadInspector);
    addAndMakeVisible (midiPianoView);
    addChildComponent (qwertyView);

    addKeyListener (this);
    setWantsKeyboardFocus (true);
    for (auto* c : std::initializer_list<juce::Component*> {
             &headerBar, &drumGridView, &drumPadInspector, &midiPianoView, &qwertyView })
        c->addKeyListener (this);

    headerBar.onLoadPadClicked = [this]()
    {
        auto& st = audioProcessor.getState();
        const auto lastDir = st.getLastFolder();
        const juce::File startDir = (lastDir.isNotEmpty() && juce::File (lastDir).isDirectory())
                                        ? juce::File (lastDir)
                                        : juce::File::getSpecialLocation (juce::File::userMusicDirectory);

        fileChooser = std::make_unique<juce::FileChooser> (
            "Select Drum Sample for Pad " + juce::String (st.getSelectedDrumPadIndex() + 1),
            startDir,
            "*.wav;*.flac;*.mp3;*.aiff;*.aif");

        fileChooser->launchAsync (juce::FileBrowserComponent::openMode
                                      | juce::FileBrowserComponent::canSelectFiles,
                                  [this] (const juce::FileChooser& chooser)
        {
            const auto chosen = chooser.getResult();
            if (! chosen.existsAsFile())
                return;

            auto& state = audioProcessor.getState();
            state.setLastFolder (chosen.getParentDirectory().getFullPathName());
            audioProcessor.loadDrumPadFile (state.getSelectedDrumPadIndex(), chosen);
        });
    };
    headerBar.onVelocityToggled = [this] (bool enabled) { audioProcessor.getState().setVelocitySensitive (enabled); };
    headerBar.onInputViewModeChanged = [this] (InputViewMode mode)
    {
        auto cfg = audioProcessor.getState().getInputViewConfig();
        cfg.mode = mode;
        audioProcessor.getState().setInputViewConfig (cfg);
    };
    headerBar.onMidiKeyCountChanged = [this] (int count)
    {
        auto cfg = audioProcessor.getState().getInputViewConfig();
        cfg.midiKeyCount = count;
        cfg.baseOctave = (count == 25) ? 2 : (count == 49 ? 1 : 0);
        audioProcessor.getState().setInputViewConfig (cfg);
    };

    drumGridView.onPadSelected = [this] (int slot) { audioProcessor.getState().selectDrumPad (slot); };
    drumGridView.onPadRenameRequested = [this] (int slot)
    {
        audioProcessor.getState().selectDrumPad (slot);
        drumPadInspector.focusNameEditor();
    };
    drumGridView.onPadSwapped = [this] (int a, int b) { audioProcessor.getState().swapDrumPads (a, b); };
    drumGridView.onFileDroppedOnPad = [this] (int slot, const juce::File& file)
    {
        audioProcessor.getState().selectDrumPad (slot);
        audioProcessor.getState().setLastFolder (file.getParentDirectory().getFullPathName());
        audioProcessor.loadDrumPadFile (slot, file);
    };
    drumGridView.onPadMuteToggled = [this] (int slot, bool muted)
    {
        if (const auto* p = audioProcessor.getState().getDrumPad (slot))
        {
            DrumPad updated = *p;
            updated.muted = muted;
            audioProcessor.getState().updateDrumPad (slot, updated);
        }
    };
    drumGridView.onPadSoloToggled = [this] (int slot, bool soloed)
    {
        if (const auto* p = audioProcessor.getState().getDrumPad (slot))
        {
            DrumPad updated = *p;
            updated.soloed = soloed;
            audioProcessor.getState().updateDrumPad (slot, updated);
        }
    };

    drumPadInspector.onPadEdited = [this] (const DrumPad& updated)
    {
        audioProcessor.getState().updateDrumPad (updated.slotIndex, updated);
    };
    drumPadInspector.onLearnKeyToggled = [this] (bool active)
    {
        learnKeyMode = active;
        midiPianoView.setLearnMode (active);
    };
    drumPadInspector.onClearSlotClicked = [this] (int slot)
    {
        audioProcessor.getState().clearDrumPad (slot);
    };

    midiPianoView.onNoteOn = [this] (int note) { handleNoteOnInput (note); };
    midiPianoView.onNoteOff = [this] (int note) { handleNoteOffInput (note); };
    midiPianoView.onKeyClickedForLearn = [this] (int note)
    {
        auto& st = audioProcessor.getState();
        st.remapDrumPadToNote (st.getSelectedDrumPadIndex(), note);
        learnKeyMode = false;
        midiPianoView.setLearnMode (false);
        drumPadInspector.setLearnActive (false);
    };
    qwertyView.onNoteOn = [this] (int note) { handleNoteOnInput (note); };
    qwertyView.onNoteOff = [this] (int note) { handleNoteOffInput (note); };

    audioProcessor.onStateChanged = [safeThis = juce::Component::SafePointer<DrummerAudioProcessorEditor> (this)]()
    {
        if (safeThis != nullptr)
            safeThis->syncFromProcessor();
    };

    syncFromProcessor();
    startTimerHz (30);
    setResizable (true, true);
    setResizeLimits (900, 560, 2560, 1440);
    setSize (1280, 720);
}

DrummerAudioProcessorEditor::~DrummerAudioProcessorEditor()
{
    stopTimer();
    for (auto* c : std::initializer_list<juce::Component*> {
             &headerBar, &drumGridView, &drumPadInspector, &midiPianoView, &qwertyView })
        c->removeKeyListener (this);
    removeKeyListener (this);
    audioProcessor.onStateChanged = nullptr;
}

void DrummerAudioProcessorEditor::timerCallback()
{
    DiagnosticsLog::instance().flushAudioEvents();
}

void DrummerAudioProcessorEditor::handleNoteOnInput (int midiNote)
{
    midiPianoView.setNoteActive (midiNote, true);
    qwertyView.setNoteActive (midiNote, true);

    if (learnKeyMode)
    {
        auto& st = audioProcessor.getState();
        st.remapDrumPadToNote (st.getSelectedDrumPadIndex(), midiNote);
        learnKeyMode = false;
        midiPianoView.setLearnMode (false);
        drumPadInspector.setLearnActive (false);
        return;
    }

    audioProcessor.sendUiNoteOn (midiNote);
}

void DrummerAudioProcessorEditor::handleNoteOffInput (int midiNote)
{
    midiPianoView.setNoteActive (midiNote, false);
    qwertyView.setNoteActive (midiNote, false);
    audioProcessor.sendUiNoteOff (midiNote);
}

void DrummerAudioProcessorEditor::syncFromProcessor()
{
    const auto& st = audioProcessor.getState();
    const auto& pads = st.getDrumPads();
    int loaded = 0;
    std::vector<Chop> proxy;
    for (const auto& p : pads)
    {
        if (! p.hasSample())
            continue;
        ++loaded;
        proxy.push_back ({ static_cast<uint32_t> (p.slotIndex + 1), p.assignedNote });
    }

    headerBar.setLoadedCount (loaded);
    headerBar.setVelocitySensitive (st.isVelocitySensitive());
    headerBar.setInputViewConfig (st.getInputViewConfig());

    drumGridView.setDrumPads (pads, st.getSelectedDrumPadIndex());
    drumPadInspector.setDrumPad (st.getSelectedDrumPad());

    const bool isQwerty = (st.getInputViewConfig().mode == InputViewMode::Qwerty);
    midiPianoView.setVisible (! isQwerty);
    midiPianoView.setConfig (st.getInputViewConfig());
    qwertyView.setVisible (isQwerty);

    const uint32_t selId = static_cast<uint32_t> (st.getSelectedDrumPadIndex() + 1);
    midiPianoView.setChops (proxy, selId, PlaybackMode::Chop);
    qwertyView.setChops (proxy, selId, PlaybackMode::Chop);

    resized();
    repaint();
}

void DrummerAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
}

void DrummerAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    headerBar.setBounds (bounds.removeFromTop (DrummerHeaderBar::preferredHeight));

    const bool isQwerty = (audioProcessor.getState().getInputViewConfig().mode == InputViewMode::Qwerty);
    auto kbdArea = bounds.removeFromBottom (isQwerty ? 172 : 154).reduced (16, 8);
    midiPianoView.setBounds (kbdArea);
    qwertyView.setBounds (kbdArea);

    drumPadInspector.setBounds (bounds.removeFromBottom (DrumPadInspectorStrip::preferredHeight).reduced (16, 6));
    drumGridView.setBounds (bounds.reduced (16, 10));
}

bool DrummerAudioProcessorEditor::keyPressed (const juce::KeyPress& key, juce::Component* originatingComponent)
{
    if (dynamic_cast<juce::TextEditor*> (originatingComponent) != nullptr)
        return false;

    const int code = key.getKeyCode();
    if (code == juce::KeyPress::spaceKey || code == juce::KeyPress::returnKey)
    {
        audioProcessor.stopAllVoices();
        return true;
    }
    if (code == juce::KeyPress::escapeKey && learnKeyMode)
    {
        learnKeyMode = false;
        midiPianoView.setLearnMode (false);
        drumPadInspector.setLearnActive (false);
        return true;
    }
    if (audioProcessor.getState().getInputViewConfig().mode == InputViewMode::Qwerty)
        return qwertyView.handleKeyDown (key);
    return false;
}

bool DrummerAudioProcessorEditor::keyStateChanged (bool isKeyDown, juce::Component*)
{
    if (! isKeyDown && audioProcessor.getState().getInputViewConfig().mode == InputViewMode::Qwerty)
    {
        static constexpr int kCodes[] = { 'A','S','D','F','G','H','J','K','L',';','W','E','T','Y','U','O','P' };
        bool handled = false;
        for (int kc : kCodes)
            if (! juce::KeyPress::isKeyCurrentlyDown (kc))
                handled = qwertyView.handleKeyUp (kc) || handled;
        return handled;
    }
    return false;
}
