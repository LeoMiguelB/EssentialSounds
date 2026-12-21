#pragma once

#include "model/SessionTypes.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

class HeaderBar final : public juce::Component
{
public:
    enum class KeyStatus
    {
        Idle,
        Analyzing,
        Ready
    };

    static constexpr int preferredHeight = 52;

    HeaderBar();
    ~HeaderBar() override = default;

    void setAppMode (AppMode mode);
    void setFileName (const juce::String& name);
    void setKeyStatus (KeyStatus status, const juce::String& keyLabel = {});
    void setUndoRedoEnabled (bool canUndo, bool canRedo);
    void setInputViewConfig (const InputViewConfig& config);
    void setSpectrumOpen (bool open);

    std::function<void (AppMode)> onAppModeChanged;
    std::function<void()> onLoadFileClicked;
    std::function<void()> onUndoClicked;
    std::function<void()> onRedoClicked;
    std::function<void (InputViewMode)> onInputViewModeChanged;
    std::function<void (int keyCount)> onMidiKeyCountChanged;
    std::function<void (bool open)> onSpectrumToggled;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    juce::String getKeyBadgeText() const;
    void refreshButtonStyles();

    AppMode appMode = AppMode::Sampler;
    juce::String fileName;
    KeyStatus keyStatus = KeyStatus::Idle;
    juce::String keyLabel;
    InputViewConfig viewConfig;
    bool spectrumOpen = false;

    juce::TextButton loadFileBtn { "Load File" };
    juce::TextButton samplerModeBtn { "Sampler" };
    juce::TextButton drumsModeBtn { "Drums" };
    juce::TextButton undoBtn { "Undo" };
    juce::TextButton redoBtn { "Redo" };
    juce::TextButton midiBtn { "MIDI Piano" };
    juce::TextButton qwertyBtn { "QWERTY" };
    juce::TextButton k25Btn { "25" };
    juce::TextButton k49Btn { "49" };
    juce::TextButton k61Btn { "61" };
    juce::TextButton k88Btn { "88" };
    juce::TextButton spectrumBtn { "Spectrum" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HeaderBar)
};
