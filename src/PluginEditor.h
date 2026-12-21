#pragma once

#include "PluginProcessor.h"
#include "ui/ChopInspectorStrip.h"
#include "ui/DrumGridView.h"
#include "ui/DrumPadInspectorStrip.h"
#include "ui/EmptyStateView.h"
#include "ui/HeaderBar.h"
#include "ui/MidiPianoView.h"
#include "ui/QwertyKeyboardView.h"
#include "ui/SpectrumInspectorView.h"
#include "ui/TimelineView.h"
#include "ui/Toolbar.h"
#include "workflows/LiveSliceController.h"

class SamplingPluginAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                 public juce::FileDragAndDropTarget,
                                                 public juce::KeyListener,
                                                 private juce::Timer
{
public:
    explicit SamplingPluginAudioProcessorEditor (SamplingPluginAudioProcessor&);
    ~SamplingPluginAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray& files, int x, int y) override;
    void fileDragExit (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

    bool keyPressed (const juce::KeyPress& key, juce::Component* originatingComponent) override;
    bool keyStateChanged (bool isKeyDown, juce::Component* originatingComponent) override;

private:
    void timerCallback() override;
    void syncFromProcessor();
    void handleNoteOnInput (int midiNote);
    void handleNoteOffInput (int midiNote);

    SamplingPluginAudioProcessor& audioProcessor;
    LiveSliceController liveSlice;

    HeaderBar headerBar;
    Toolbar toolbar;
    EmptyStateView emptyStateView;
    TimelineView timelineView;
    SpectrumInspectorView spectrumView;
    ChopInspectorStrip chopInspector;
    DrumGridView drumGridView;
    DrumPadInspectorStrip drumPadInspector;
    MidiPianoView midiPianoView;
    QwertyKeyboardView qwertyView;

    std::unique_ptr<juce::FileChooser> fileChooser;
    bool spectrumOpen = false;
    bool learnKeyMode = false;
    bool armedLiveSlice = false;
    bool warpLocked = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamplingPluginAudioProcessorEditor)
};
