#pragma once

#include <functional>
#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

class EmptyStateView : public juce::Component
{
public:
    EmptyStateView();
    ~EmptyStateView() override = default;

    std::function<void (const juce::File&)> onFileSelected;

    void setDragOver (bool isOver);
    void setErrorMessage (const juce::String& message);

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void openFileChooser();

    juce::TextButton browseButton;
    std::unique_ptr<juce::FileChooser> fileChooser;

    bool dragOver = false;
    juce::String errorMessage;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EmptyStateView)
};
