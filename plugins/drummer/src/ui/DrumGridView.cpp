#include "ui/DrumGridView.h"

namespace
{
const juce::Colour kPanelBg      { 0xff16181d };
const juce::Colour kPadBg        { 0xff1e222a };
const juce::Colour kPadEmptyBg   { 0xff191c22 };
const juce::Colour kPadSelBg     { 0xff223a47 };
const juce::Colour kBorder       { 0xff323744 };
const juce::Colour kAccent       { 0xff5ec2e6 };
const juce::Colour kChokeGreen   { 0xff44c78a };
const juce::Colour kChokeGreenBg { 0xff1d3d32 };
const juce::Colour kMuteRed      { 0xfff06a6a };
const juce::Colour kMuteRedBg    { 0xff472426 };
const juce::Colour kSoloAmber    { 0xfff0b254 };
const juce::Colour kSoloAmberBg  { 0xff42341c };
const juce::Colour kTextPrimary  { 0xfff2f4f8 };
const juce::Colour kTextMuted    { 0xff9aa3b5 };
const juce::Colour kTextDim      { 0xff6b7385 };

bool isSupportedAudio (const juce::String& path)
{
    const auto ext = juce::File (path).getFileExtension().toLowerCase();
    return ext == ".wav" || ext == ".flac" || ext == ".mp3" || ext == ".aiff" || ext == ".aif";
}

juce::String noteToName (int midiNote)
{
    return juce::MidiMessage::getMidiNoteName (midiNote, true, true, 3);
}
} // namespace

DrumGridView::DrumGridView() = default;

void DrumGridView::setDrumPads (const std::array<DrumPad, kNumDrumPads>& newPads, int selectedIndex)
{
    pads = newPads;
    selectedSlot = juce::jlimit (0, kNumDrumPads - 1, selectedIndex);
    repaint();
}

juce::Rectangle<int> DrumGridView::getSlotBounds (int slotIndex) const
{
    const int cols = 4;
    const int rows = 4;
    const int gap = 10;
    const int headerH = 22;

    auto area = getLocalBounds();
    area.removeFromTop (headerH);

    const int cellW = juce::jmax (1, (area.getWidth() - gap * (cols - 1)) / cols);
    const int cellH = juce::jmax (1, (area.getHeight() - gap * (rows - 1)) / rows);

    const int col = slotIndex % cols;
    const int row = slotIndex / cols;
    return { area.getX() + col * (cellW + gap),
             area.getY() + row * (cellH + gap),
             cellW, cellH };
}

juce::Rectangle<int> DrumGridView::getSoloButtonBounds (const juce::Rectangle<int>& slotRect) const
{
    return { slotRect.getRight() - 32, slotRect.getY() + 10, 22, 22 };
}

juce::Rectangle<int> DrumGridView::getMuteButtonBounds (const juce::Rectangle<int>& slotRect) const
{
    return { slotRect.getRight() - 58, slotRect.getY() + 10, 22, 22 };
}

int DrumGridView::findSlotAt (juce::Point<int> pos) const
{
    for (int i = 0; i < kNumDrumPads; ++i)
        if (getSlotBounds (i).contains (pos))
            return i;
    return -1;
}

void DrumGridView::paint (juce::Graphics& g)
{
    g.fillAll (kPanelBg);

    // Subtle subheader caption matching Board 06
    g.setColour (kTextDim);
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText (juce::String::fromUTF8 ("16-SLOT DRUM GRID \xc2\xb7 Single active mode (open another plugin instance for Sample Chops + Drums) \xc2\xb7 Drag WAV / FLAC / MP3 / AIFF onto any slot"),
                getLocalBounds().removeFromTop (18),
                juce::Justification::centredLeft, true);

    for (int i = 0; i < kNumDrumPads; ++i)
    {
        const auto& pad = pads[static_cast<size_t> (i)];
        const auto rect = getSlotBounds (i);
        const auto rf = rect.toFloat();
        const bool isSelected = (i == selectedSlot);
        const bool isHover = (i == dragHoverSlot);
        const bool isDragSrc = (isDraggingPad && i == dragSourceSlot);
        const bool loaded = pad.hasSample();

        g.setColour (isHover ? kPadSelBg : (isSelected ? kPadSelBg : (loaded ? kPadBg : kPadEmptyBg)));
        g.fillRoundedRectangle (rf, 7.0f);

        g.setColour (isHover ? kAccent : (isDragSrc ? kSoloAmber : (isSelected ? kAccent : kBorder)));
        g.drawRoundedRectangle (rf.reduced (0.5f), 7.0f, (isSelected || isHover || isDragSrc) ? 1.8f : 1.0f);

        // Key badge (always visible)
        const auto badgeRect = juce::Rectangle<float> (rf.getX() + 10.0f, rf.getY() + 10.0f, 38.0f, 22.0f);
        g.setColour (loaded ? (isSelected ? kAccent : juce::Colour (0xff262c38)) : juce::Colour (0xff22252d));
        g.fillRoundedRectangle (badgeRect, 4.0f);
        g.setColour (loaded ? (isSelected ? juce::Colour (0xff101419) : kAccent) : kTextDim);
        g.setFont (juce::Font (juce::FontOptions (10.5f).withStyle ("Bold")));
        g.drawText (noteToName (pad.assignedNote), badgeRect.toNearestInt(), juce::Justification::centred, false);

        if (! loaded)
        {
            g.setColour (kTextDim);
            g.setFont (juce::Font (juce::FontOptions (11.0f)));
            g.drawText ("Slot " + juce::String (i + 1),
                        rect.withLeft (rect.getX() + 54).withHeight (38),
                        juce::Justification::centredLeft, true);

            g.setFont (juce::Font (juce::FontOptions (10.5f)));
            g.drawText ("Drop WAV / FLAC / MP3",
                        rect.withTrimmedTop (22),
                        juce::Justification::centred, true);
            continue;
        }

        // Mute / Solo buttons
        const auto mRect = getMuteButtonBounds (rect).toFloat();
        const auto sRect = getSoloButtonBounds (rect).toFloat();

        g.setColour (pad.muted ? kMuteRedBg : juce::Colour (0xff262a34));
        g.fillRoundedRectangle (mRect, 4.0f);
        g.setColour (pad.muted ? kMuteRed : kBorder);
        g.drawRoundedRectangle (mRect.reduced (0.5f), 4.0f, 1.0f);
        g.setColour (pad.muted ? kMuteRed : kTextMuted);
        g.setFont (juce::Font (juce::FontOptions (10.0f).withStyle ("Bold")));
        g.drawText ("M", mRect.toNearestInt(), juce::Justification::centred, false);

        g.setColour (pad.soloed ? kSoloAmberBg : juce::Colour (0xff262a34));
        g.fillRoundedRectangle (sRect, 4.0f);
        g.setColour (pad.soloed ? kSoloAmber : kBorder);
        g.drawRoundedRectangle (sRect.reduced (0.5f), 4.0f, 1.0f);
        g.setColour (pad.soloed ? kSoloAmber : kTextMuted);
        g.drawText ("S", sRect.toNearestInt(), juce::Justification::centred, false);

        // Choke badge (only when assigned to A or B)
        int nameRightEdge = mRect.toNearestInt().getX() - 6;
        if (pad.chokeGroup != ChokeGroup::None)
        {
            const juce::String chokeText = (pad.chokeGroup == ChokeGroup::A) ? "CHOKE A" : "CHOKE B";
            const auto chokeRect = juce::Rectangle<float> (static_cast<float> (mRect.getX() - 62.0f),
                                                           rf.getY() + 10.0f, 56.0f, 22.0f);
            g.setColour (kChokeGreenBg);
            g.fillRoundedRectangle (chokeRect, 4.0f);
            g.setColour (kChokeGreen);
            g.drawRoundedRectangle (chokeRect.reduced (0.5f), 4.0f, 1.0f);
            g.setFont (juce::Font (juce::FontOptions (9.5f).withStyle ("Bold")));
            g.drawText (chokeText, chokeRect.toNearestInt(), juce::Justification::centred, false);
            nameRightEdge = chokeRect.toNearestInt().getX() - 6;
        }

        // Pad display name & filename
        const int textLeft = rect.getX() + 56;
        const int textW = juce::jmax (10, nameRightEdge - textLeft);
        g.setColour (kTextPrimary);
        g.setFont (juce::Font (juce::FontOptions (13.0f).withStyle ("Bold")));
        const juce::String displayName = pad.name.empty() ? pad.asset->displayName : juce::String (pad.name);
        g.drawText (displayName, textLeft, rect.getY() + 10, textW, 22, juce::Justification::centredLeft, true);

        g.setColour (isSelected ? juce::Colour (0xffa9cfe0) : kTextDim);
        g.setFont (juce::Font (juce::FontOptions (10.5f)));
        g.drawText (pad.asset->file.getFileName(),
                    rect.getX() + 12, rect.getBottom() - 24, rect.getWidth() - 24, 16,
                    juce::Justification::centredLeft, true);
    }
}

void DrumGridView::mouseDown (const juce::MouseEvent& event)
{
    const int slot = findSlotAt (event.getPosition());
    if (slot < 0)
        return;

    const auto& pad = pads[static_cast<size_t> (slot)];
    const auto rect = getSlotBounds (slot);

    if (pad.hasSample())
    {
        if (getMuteButtonBounds (rect).contains (event.getPosition()))
        {
            if (onPadMuteToggled)
                onPadMuteToggled (slot, ! pad.muted);
            return;
        }
        if (getSoloButtonBounds (rect).contains (event.getPosition()))
        {
            if (onPadSoloToggled)
                onPadSoloToggled (slot, ! pad.soloed);
            return;
        }
    }

    selectedSlot = slot;
    dragSourceSlot = slot;
    isDraggingPad = false;
    if (onPadSelected)
        onPadSelected (slot);
    repaint();
}

void DrumGridView::mouseDrag (const juce::MouseEvent& event)
{
    if (dragSourceSlot < 0)
        return;

    if (! isDraggingPad && event.getDistanceFromDragStart() > 8)
        isDraggingPad = true;

    if (isDraggingPad)
    {
        const int target = findSlotAt (event.getPosition());
        const int nextHover = (target >= 0 && target != dragSourceSlot) ? target : -1;
        if (nextHover != dragHoverSlot)
        {
            dragHoverSlot = nextHover;
            repaint();
        }
    }
}

void DrumGridView::mouseUp (const juce::MouseEvent& event)
{
    if (isDraggingPad && dragSourceSlot >= 0)
    {
        const int target = findSlotAt (event.getPosition());
        if (target >= 0 && target != dragSourceSlot && onPadSwapped)
            onPadSwapped (dragSourceSlot, target);
    }

    dragSourceSlot = -1;
    dragHoverSlot = -1;
    isDraggingPad = false;
    repaint();
}

void DrumGridView::mouseDoubleClick (const juce::MouseEvent& event)
{
    const int slot = findSlotAt (event.getPosition());
    if (slot < 0)
        return;

    selectedSlot = slot;
    if (onPadSelected)
        onPadSelected (slot);
    if (onPadRenameRequested)
        onPadRenameRequested (slot);
    repaint();
}

bool DrumGridView::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (isSupportedAudio (f))
            return true;
    return false;
}

void DrumGridView::fileDragMove (const juce::StringArray&, int x, int y)
{
    const int slot = findSlotAt ({ x, y });
    if (slot != dragHoverSlot)
    {
        dragHoverSlot = slot;
        repaint();
    }
}

void DrumGridView::fileDragExit (const juce::StringArray&)
{
    dragHoverSlot = -1;
    repaint();
}

void DrumGridView::filesDropped (const juce::StringArray& files, int x, int y)
{
    const int slot = juce::jmax (0, findSlotAt ({ x, y }));
    dragHoverSlot = -1;

    for (const auto& f : files)
    {
        if (isSupportedAudio (f))
        {
            if (onFileDroppedOnPad)
                onFileDroppedOnPad (slot, juce::File (f));
            break;
        }
    }
    repaint();
}