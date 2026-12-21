#pragma once

#include "PluginProcessor.h"
#include "ui/DrumGridView.h"
#include "ui/DrumPadInspectorStrip.h"
#include "ui/DrummerHeaderBar.h"
#include "ui/MidiPianoView.h"
#include "ui/QwertyKeyboardView.h"

#include <memory>

class DrummerAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                          public juce::KeyListener,
                                          private juce::Timer
{
public:
    explicit DrummerAudioProcessorEditor (DrummerAudioProcessor&);
    ~DrummerAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool keyPressed (const juce::KeyPress& key, juce::Component* originatingComponent) override;
    bool keyStateChanged (bool isKeyDown, juce::Component* originatingComponent) override;

private:
    void timerCallback() override;
    void syncFromProcessor();
    void handleNoteOnInput (int midiNote);
    void handleNoteOffInput (int midiNote);

    DrummerAudioProcessor& audioProcessor;
    DrummerHeaderBar headerBar;
    DrumGridView drumGridView;
    DrumPadInspectorStrip drumPadInspector;
    MidiPianoView midiPianoView;
    QwertyKeyboardView qwertyView;
    juce::TooltipWindow tooltipWindow { this, 500 };
    std::unique_ptr<juce::FileChooser> fileChooser;
    bool learnKeyMode = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrummerAudioProcessorEditor)
};
