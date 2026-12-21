#pragma once

#include "model/SessionTypes.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

class DrummerHeaderBar final : public juce::Component
{
public:
    static constexpr int preferredHeight = 52;

    DrummerHeaderBar();
    ~DrummerHeaderBar() override = default;

    void setLoadedCount (int count);
    void setVelocitySensitive (bool enabled);
    void setInputViewConfig (const InputViewConfig& config);

    std::function<void()> onLoadPadClicked;
    std::function<void (bool)> onVelocityToggled;
    std::function<void (InputViewMode)> onInputViewModeChanged;
    std::function<void (int keyCount)> onMidiKeyCountChanged;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void refreshStyles();

    int loadedCount = 0;
    bool velocitySensitive = true;
    InputViewConfig viewConfig;

    juce::TextButton loadPadBtn { "Load Pad" };
    juce::TextButton velBtn     { "Vel: ON" };
    juce::TextButton midiBtn    { "MIDI Piano" };
    juce::TextButton qwertyBtn  { "QWERTY" };
    juce::TextButton k25Btn     { "25" };
    juce::TextButton k49Btn     { "49" };
    juce::TextButton k61Btn     { "61" };
    juce::TextButton k88Btn     { "88" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrummerHeaderBar)
};
