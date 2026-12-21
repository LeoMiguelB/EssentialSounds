#include "ui/MidiPianoView.h"

namespace
{
    const juce::Colour kBgColour { 0xff0f1216 };
    const juce::Colour kKeyBorderColour { 0xff1c2128 };
    const juce::Colour kWhiteKeyColour { 0xffeceff4 };
    const juce::Colour kWhiteMappedColour { 0xffd3e7f0 };
    const juce::Colour kBlackKeyColour { 0xff121418 };
    const juce::Colour kBlackMappedColour { 0xff2e4c5c };
    const juce::Colour kSelectedColour { 0xff5ec2e6 };
    const juce::Colour kActiveFillColour { 0xff7cd4f2 };
    const juce::Colour kActiveRingColour { 0xff9be6ff };
    const juce::Colour kTextDarkColour { 0xff121418 };
    const juce::Colour kTextLightColour { 0xffeceff4 };
    const juce::Colour kLearnAccentColour { 0xfff0b44c };

    int sanitizeKeyCount (int count) noexcept
    {
        if (count == 25 || count == 49 || count == 61 || count == 88)
            return count;
        return 25;
    }
}

MidiPianoView::MidiPianoView()
{
    setOpaque (true);
    activeNotes_.fill (false);
}

void MidiPianoView::setConfig (const InputViewConfig& config)
{
    config_ = config;
    config_.midiKeyCount = sanitizeKeyCount (config_.midiKeyCount);
    rebuildKeyLayout();
    repaint();
}

void MidiPianoView::setChops (const std::vector<Chop>& chops, uint32_t selectedChopId, PlaybackMode mode)
{
    selectedChopId_ = selectedChopId;
    playbackMode_ = mode;
    noteToChopId_.clear();
    noteToChopId_.reserve (chops.size());

    for (const auto& chop : chops)
    {
        if (chop.assignedNote >= 0 && chop.assignedNote < 128)
            noteToChopId_[chop.assignedNote] = chop.id;
    }

    repaint();
}

void MidiPianoView::setNoteActive (int midiNote, bool active)
{
    if (midiNote < 0 || midiNote >= 128)
        return;

    if (activeNotes_[static_cast<size_t> (midiNote)] != active)
    {
        activeNotes_[static_cast<size_t> (midiNote)] = active;
        repaint();
    }
}

void MidiPianoView::setLearnMode (bool enabled)
{
    if (learnMode_ != enabled)
    {
        learnMode_ = enabled;
        repaint();
    }
}

bool MidiPianoView::isBlackKey (int midiNote) noexcept
{
    const int noteInOctave = ((midiNote % 12) + 12) % 12;
    return noteInOctave == 1 || noteInOctave == 3 || noteInOctave == 6
        || noteInOctave == 8 || noteInOctave == 10;
}

int MidiPianoView::getStartNote() const noexcept
{
    const int keyCount = sanitizeKeyCount (config_.midiKeyCount);
    if (keyCount == 88)
        return 21; // A0

    const int rawStart = (config_.baseOctave + 1) * 12;
    return juce::jlimit (0, 128 - keyCount, rawStart);
}

void MidiPianoView::rebuildKeyLayout()
{
    whiteKeys_.clear();
    blackKeys_.clear();

    const auto area = getLocalBounds().toFloat().reduced (1.0f);
    if (area.isEmpty())
        return;

    const int keyCount = sanitizeKeyCount (config_.midiKeyCount);
    const int startNote = getStartNote();
    const int endNote = startNote + keyCount;

    int whiteCount = 0;
    for (int note = startNote; note < endNote; ++note)
    {
        if (! isBlackKey (note))
            ++whiteCount;
    }

    if (whiteCount == 0)
        return;

    const float whiteWidth = area.getWidth() / static_cast<float> (whiteCount);
    const float whiteHeight = area.getHeight();
    const float blackWidth = whiteWidth * 0.62f;
    const float blackHeight = whiteHeight * 0.60f;

    int whiteIndex = 0;
    for (int note = startNote; note < endNote; ++note)
    {
        if (! isBlackKey (note))
        {
            const float x = area.getX() + static_cast<float> (whiteIndex) * whiteWidth;
            whiteKeys_.push_back ({ note, false, { x, area.getY(), whiteWidth, whiteHeight } });
            ++whiteIndex;
        }
        else
        {
            const float boundaryX = area.getX() + static_cast<float> (whiteIndex) * whiteWidth;
            const float x = boundaryX - blackWidth * 0.5f;
            blackKeys_.push_back ({ note, true, { x, area.getY(), blackWidth, blackHeight } });
        }
    }
}

int MidiPianoView::hitTestKey (juce::Point<float> pos) const noexcept
{
    // Check black keys first because they overlap white keys.
    for (const auto& key : blackKeys_)
    {
        if (key.bounds.contains (pos))
            return key.midiNote;
    }

    for (const auto& key : whiteKeys_)
    {
        if (key.bounds.contains (pos))
            return key.midiNote;
    }

    return -1;
}

void MidiPianoView::releaseMouseNote()
{
    if (mouseHeldNote_ >= 0)
    {
        const int noteToRelease = mouseHeldNote_;
        mouseHeldNote_ = -1;
        setNoteActive (noteToRelease, false);
        if (onNoteOff)
            onNoteOff (noteToRelease);
    }
}

void MidiPianoView::paint (juce::Graphics& g)
{
    g.fillAll (kBgColour);

    const bool isKeyboardMode = (playbackMode_ == PlaybackMode::Keyboard);
    const auto font = juce::Font (juce::FontOptions (10.0f));
    g.setFont (font);

    auto drawKey = [&] (const KeyRect& key)
    {
        const bool active = activeNotes_[static_cast<size_t> (key.midiNote)];
        const auto chopIt = noteToChopId_.find (key.midiNote);
        const bool mapped = isKeyboardMode || (chopIt != noteToChopId_.end());
        const bool selected = (! isKeyboardMode)
                           && (chopIt != noteToChopId_.end())
                           && (chopIt->second == selectedChopId_);

        juce::Colour fill = key.isBlack ? kBlackKeyColour : kWhiteKeyColour;
        if (mapped)
            fill = key.isBlack ? kBlackMappedColour : kWhiteMappedColour;
        if (selected)
            fill = kSelectedColour;
        if (active)
            fill = kActiveFillColour;

        const auto rect = key.bounds.reduced (key.isBlack ? 0.5f : 0.75f, 0.0f);
        const float corner = key.isBlack ? 2.5f : 3.0f;

        g.setColour (fill);
        g.fillRoundedRectangle (rect, corner);

        if (active)
        {
            g.setColour (kActiveRingColour);
            g.drawRoundedRectangle (rect.reduced (0.75f), corner, 1.5f);
        }
        else if (learnMode_)
        {
            g.setColour (kLearnAccentColour.withAlpha (0.45f));
            g.drawRoundedRectangle (rect.reduced (0.5f), corner, 1.0f);
        }
        else
        {
            g.setColour (kKeyBorderColour);
            g.drawRoundedRectangle (rect, corner, 0.75f);
        }

        if (isKeyboardMode && key.midiNote == 60)
        {
            g.setColour (key.isBlack ? kTextLightColour : kTextDarkColour);
            const auto labelArea = rect.withTop (rect.getBottom() - 18.0f);
            g.drawFittedText ("0 st", labelArea.toNearestInt(), juce::Justification::centred, 1);
        }
        else if (! key.isBlack && (key.midiNote % 12) == 0 && rect.getWidth() >= 18.0f)
        {
            const int octave = (key.midiNote / 12) - 1;
            g.setColour (kTextDarkColour.withAlpha (0.65f));
            const auto labelArea = rect.withTop (rect.getBottom() - 16.0f);
            g.drawFittedText ("C" + juce::String (octave),
                              labelArea.toNearestInt(),
                              juce::Justification::centred,
                              1);
        }
    };

    for (const auto& key : whiteKeys_)
        drawKey (key);

    for (const auto& key : blackKeys_)
        drawKey (key);
}

void MidiPianoView::resized()
{
    rebuildKeyLayout();
}

void MidiPianoView::mouseDown (const juce::MouseEvent& event)
{
    const int note = hitTestKey (event.position);
    if (note < 0)
        return;

    if (learnMode_)
    {
        if (onKeyClickedForLearn)
            onKeyClickedForLearn (note);
        return;
    }

    releaseMouseNote();
    mouseHeldNote_ = note;
    setNoteActive (note, true);
    if (onNoteOn)
        onNoteOn (note);
}

void MidiPianoView::mouseDrag (const juce::MouseEvent& event)
{
    if (learnMode_)
        return;

    const int note = hitTestKey (event.position);
    if (note == mouseHeldNote_)
        return;

    releaseMouseNote();

    if (note >= 0)
    {
        mouseHeldNote_ = note;
        setNoteActive (note, true);
        if (onNoteOn)
            onNoteOn (note);
    }
}

void MidiPianoView::mouseUp (const juce::MouseEvent&)
{
    releaseMouseNote();
}

void MidiPianoView::mouseExit (const juce::MouseEvent&)
{
    releaseMouseNote();
}
