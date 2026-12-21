#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "model/SessionTypes.h"
#include "ui/RotaryKnob.h"

#include <functional>

class ChopInspectorStrip final : public juce::Component
{
public:
    static constexpr int preferredHeight = 96;

    ChopInspectorStrip();

    void setChop (const Chop* chop, double sampleRate, PlaybackMode mode);
    void setGlobalEndBehavior (ChopEndBehavior behavior);
    void setDeclickMode (DeclickMode mode);
    void setLearnActive (bool active);

    void paint (juce::Graphics& g) override;
    void resized() override;

    std::function<void (const Chop&)> onChopEdited;
    std::function<void (ChopEndBehavior)> onGlobalEndBehaviorChanged;
    std::function<void (DeclickMode)> onDeclickModeChanged;
    std::function<void (bool)> onLearnKeyToggled;

private:
    void notifyChopEdited();
    void updateControlsEnabled();
    void updateReadouts();
    void updateToggleStyles();

    static juce::String formatTime (int sampleIndex, double sampleRate);
    static juce::String noteNumberToName (int midiNote);

    bool hasChop = false;
    Chop currentChop;
    double currentSampleRate = 44100.0;
    PlaybackMode currentMode = PlaybackMode::Chop;
    ChopEndBehavior globalEndBehavior = ChopEndBehavior::StopAtRegion;
    DeclickMode declickMode = DeclickMode::Soft;
    bool learnActive = false;

    // 4 Rotary ADSR knobs
    RotaryKnob attackKnob { "A", 0.0, 500.0, 5.0 };
    RotaryKnob decayKnob { "D", 0.0, 1000.0, 120.0 };
    RotaryKnob sustainKnob { "S", 0.0, 1.0, 1.0 };
    RotaryKnob releaseKnob { "R", 5.0, 1500.0, 40.0 };

    // Gain & Pitch compact sliders
    juce::Slider gainSlider;
    juce::Slider pitchSlider;
    juce::Label startValueLabel;
    juce::Label endValueLabel;

    // Playback & Voicing toggles
    juce::TextButton reverseButton { "Reverse" };
    juce::TextButton holdButton { "Hold" };
    juce::TextButton triggerButton { "Trigger" };
    juce::TextButton monoButton { "Mono" };
    juce::TextButton polyButton { "Poly" };

    // End behavior (Stop at Region vs Play Through) & Declick (Off | Soft | Smooth)
    juce::TextButton stopAtRegionButton { "Region" };
    juce::TextButton playThroughButton { "Play Thru" };
    juce::TextButton declickOffButton { "Off" };
    juce::TextButton declickSoftButton { "Soft" };
    juce::TextButton declickSmoothButton { "Smooth" };

    // Key map
    juce::TextButton learnKeyButton { "Learn Key" };

    // Cached layout rects for painting sections and badge
    juce::Rectangle<int> badgeBounds;
    juce::Rectangle<int> readoutsBounds;
    juce::Rectangle<int> adsrBounds;
    juce::Rectangle<int> playbackBounds;
    juce::Rectangle<int> keyMapBounds;
    juce::Rectangle<int> stretchBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChopInspectorStrip)
};
