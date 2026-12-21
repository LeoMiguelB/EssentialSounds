#pragma once

#include "model/SessionTypes.h"
#include "ui/RotaryKnob.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

class DrumPadInspectorStrip final : public juce::Component
{
public:
    static constexpr int preferredHeight = 82;

    DrumPadInspectorStrip();
    ~DrumPadInspectorStrip() override = default;

    void setDrumPad (const DrumPad* pad);
    void setLearnActive (bool active);
    void focusNameEditor();

    std::function<void (const DrumPad& updated)> onPadEdited;
    std::function<void (bool active)> onLearnKeyToggled;
    std::function<void (int slotIndex)> onClearSlotClicked;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void emitEdit();
    void refreshStyles();

    DrumPad currentPad;
    bool hasPad = false;
    bool learnActive = false;

    juce::TextEditor nameEditor;
    juce::Slider gainSlider;
    juce::Slider pitchSlider;
    RotaryKnob attackKnob  { "A", 0.5, 500.0, 5.0 };
    RotaryKnob decayKnob   { "D", 1.0, 1500.0, 120.0 };
    RotaryKnob sustainKnob { "S", 0.0, 1.0, 1.0 };
    RotaryKnob releaseKnob { "R", 2.0, 2000.0, 40.0 };

    juce::TextButton reverseBtn { "Reverse" };
    juce::TextButton holdBtn    { "Hold" };
    juce::TextButton triggerBtn { "Trigger" };

    juce::TextButton chokeNoneBtn { "None" };
    juce::TextButton chokeABtn    { "A" };
    juce::TextButton chokeBBtn    { "B" };

    juce::TextButton learnKeyBtn  { "Learn Key" };
    juce::TextButton clearSlotBtn { "Clear Slot" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumPadInspectorStrip)
};