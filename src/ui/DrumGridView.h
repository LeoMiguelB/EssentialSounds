#pragma once

#include "model/SessionTypes.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>

class DrumGridView final : public juce::Component,
                           public juce::FileDragAndDropTarget
{
public:
    DrumGridView();
    ~DrumGridView() override = default;

    void setDrumPads (const std::array<DrumPad, kNumDrumPads>& pads, int selectedIndex);

    std::function<void (int slotIndex)> onPadSelected;
    std::function<void (int slotIndex)> onPadRenameRequested;
    std::function<void (int fromSlot, int toSlot)> onPadSwapped;
    std::function<void (int slotIndex, const juce::File& file)> onFileDroppedOnPad;
    std::function<void (int slotIndex, bool muted)> onPadMuteToggled;
    std::function<void (int slotIndex, bool soloed)> onPadSoloToggled;

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;
    void mouseDoubleClick (const juce::MouseEvent& event) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragMove (const juce::StringArray& files, int x, int y) override;
    void fileDragExit (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    juce::Rectangle<int> getSlotBounds (int slotIndex) const;
    juce::Rectangle<int> getMuteButtonBounds (const juce::Rectangle<int>& slotRect) const;
    juce::Rectangle<int> getSoloButtonBounds (const juce::Rectangle<int>& slotRect) const;
    int findSlotAt (juce::Point<int> pos) const;

    std::array<DrumPad, kNumDrumPads> pads {};
    int selectedSlot = 0;
    int dragHoverSlot = -1;
    int dragSourceSlot = -1;
    bool isDraggingPad = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumGridView)
};