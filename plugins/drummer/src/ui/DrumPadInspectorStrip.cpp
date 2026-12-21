#include "ui/DrumPadInspectorStrip.h"

namespace
{
const juce::Colour kStripBg      { 0xff1c1f26 };
const juce::Colour kBorder       { 0xff323744 };
const juce::Colour kAccent       { 0xff5ec2e6 };
const juce::Colour kAccentSoft   { 0xff223a47 };
const juce::Colour kChokeGreen   { 0xff44c78a };
const juce::Colour kChokeGreenBg { 0xff1d3d32 };
const juce::Colour kBtnBg        { 0xff252932 };
const juce::Colour kTextPrimary  { 0xfff2f4f8 };
const juce::Colour kTextMuted    { 0xff9aa3b5 };
const juce::Colour kTextDim      { 0xff6b7385 };

void styleBtn (juce::TextButton& b, bool active, juce::Colour onBg = kAccentSoft, juce::Colour onFg = kAccent)
{
    b.setColour (juce::TextButton::buttonColourId, active ? onBg : kBtnBg);
    b.setColour (juce::TextButton::buttonOnColourId, onBg);
    b.setColour (juce::TextButton::textColourOffId, active ? onFg : kTextMuted);
    b.setColour (juce::TextButton::textColourOnId, onFg);
}

void configureSlider (juce::Slider& s, double minVal, double maxVal, double step, double initVal, const juce::String& suffix)
{
    s.setSliderStyle (juce::Slider::LinearBar);
    s.setRange (minVal, maxVal, step);
    s.setValue (initVal, juce::dontSendNotification);
    s.setTextValueSuffix (suffix);
    s.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff14161b));
    s.setColour (juce::Slider::trackColourId, kAccentSoft);
    s.setColour (juce::Slider::textBoxTextColourId, kTextPrimary);
    s.setColour (juce::Slider::textBoxOutlineColourId, kBorder);
}
} // namespace

DrumPadInspectorStrip::DrumPadInspectorStrip()
{
    nameEditor.setMultiLine (false);
    nameEditor.setReturnKeyStartsNewLine (false);
    nameEditor.setSelectAllWhenFocused (true);
    nameEditor.setJustification (juce::Justification::centredLeft);
    nameEditor.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff14161b));
    nameEditor.setColour (juce::TextEditor::outlineColourId, kBorder);
    nameEditor.setColour (juce::TextEditor::focusedOutlineColourId, kAccent);
    nameEditor.setColour (juce::TextEditor::textColourId, kTextPrimary);
    auto commitName = [this]()
    {
        if (! hasPad)
            return;
        const auto nextName = nameEditor.getText().trim().toStdString();
        if (nextName != currentPad.name)
        {
            currentPad.name = nextName;
            emitEdit();
        }
    };
    nameEditor.onReturnKey = [this, commitName]()
    {
        commitName();
        nameEditor.giveAwayKeyboardFocus();
    };
    nameEditor.onFocusLost = commitName;
    addAndMakeVisible (nameEditor);

    configureSlider (gainSlider, -48.0, 12.0, 0.5, 0.0, " dB");
    gainSlider.setDoubleClickReturnValue (true, 0.0);
    gainSlider.onValueChange = [this]()
    {
        currentPad.gainDb = static_cast<float> (gainSlider.getValue());
        emitEdit();
    };

    configureSlider (pitchSlider, -24.0, 24.0, 1.0, 0.0, " st");
    pitchSlider.setDoubleClickReturnValue (true, 0.0);
    pitchSlider.onValueChange = [this]()
    {
        currentPad.pitchSemitones = static_cast<float> (pitchSlider.getValue());
        emitEdit();
    };

    attackKnob.setSkewFactor (0.4);
    attackKnob.onValueChanged = [this] (double v) { currentPad.adsr.attackMs = static_cast<float> (v); emitEdit(); };

    decayKnob.setSkewFactor (0.4);
    decayKnob.onValueChanged = [this] (double v) { currentPad.adsr.decayMs = static_cast<float> (v); emitEdit(); };

    sustainKnob.onValueChanged = [this] (double v) { currentPad.adsr.sustain = static_cast<float> (v); emitEdit(); };

    releaseKnob.setSkewFactor (0.4);
    releaseKnob.onValueChanged = [this] (double v) { currentPad.adsr.releaseMs = static_cast<float> (v); emitEdit(); };

    reverseBtn.onClick = [this]() { currentPad.reverse = ! currentPad.reverse; refreshStyles(); emitEdit(); };
    holdBtn.onClick    = [this]() { currentPad.playbackBehavior = ChopPlaybackBehavior::Hold; refreshStyles(); emitEdit(); };
    triggerBtn.onClick = [this]() { currentPad.playbackBehavior = ChopPlaybackBehavior::Trigger; refreshStyles(); emitEdit(); };

    chokeNoneBtn.onClick = [this]() { currentPad.chokeGroup = ChokeGroup::None; refreshStyles(); emitEdit(); };
    chokeABtn.onClick    = [this]() { currentPad.chokeGroup = ChokeGroup::A;    refreshStyles(); emitEdit(); };
    chokeBBtn.onClick    = [this]() { currentPad.chokeGroup = ChokeGroup::B;    refreshStyles(); emitEdit(); };

    learnKeyBtn.onClick = [this]()
    {
        learnActive = ! learnActive;
        refreshStyles();
        if (onLearnKeyToggled)
            onLearnKeyToggled (learnActive);
    };

    clearSlotBtn.onClick = [this]()
    {
        if (hasPad && onClearSlotClicked)
            onClearSlotClicked (currentPad.slotIndex);
    };

    for (auto* c : std::initializer_list<juce::Component*> {
             &gainSlider, &pitchSlider,
             &attackKnob, &decayKnob, &sustainKnob, &releaseKnob,
             &reverseBtn, &holdBtn, &triggerBtn,
             &chokeNoneBtn, &chokeABtn, &chokeBBtn,
             &learnKeyBtn, &clearSlotBtn })
    {
        addAndMakeVisible (c);
    }

    nameEditor.setTooltip ("Rename the selected drum pad (double-click a pad on the grid to edit; Enter saves).");
    gainSlider.setTooltip ("Pad volume in dB (-48 to +12 dB; double-click resets to 0 dB).");
    pitchSlider.setTooltip ("Pad pitch shift in semitones (-24 to +24 st; double-click resets to 0 st).");
    attackKnob.setTooltip ("Envelope Attack (ms): drag up/down, Shift for fine control, double-click to reset.");
    decayKnob.setTooltip ("Envelope Decay (ms): time from peak down to Sustain level.");
    sustainKnob.setTooltip ("Envelope Sustain (0–1): held level while a note is down.");
    releaseKnob.setTooltip ("Envelope Release (ms): fade-out time after note ends.");
    reverseBtn.setTooltip ("Reverse: play the drum hit backward.");
    holdBtn.setTooltip ("Hold: pad stops (enters Release) when you release the key.");
    triggerBtn.setTooltip ("Trigger: one tap plays the full drum hit (Space / Enter silences early).");
    chokeNoneBtn.setTooltip ("Choke None: pad rings out freely and never cuts off or gets cut off by other pads.");
    chokeABtn.setTooltip ("Choke Group A: triggering this pad immediately cuts off any other playing pad in Group A (e.g., Closed HH stops Open HH).");
    chokeBBtn.setTooltip ("Choke Group B: independent cut-off group (e.g., tight overlapping 808s or percussion).");
    learnKeyBtn.setTooltip ("Learn Key: click, then press any MIDI or QWERTY key to remap this pad (Esc cancels).");
    clearSlotBtn.setTooltip ("Clear Slot: remove the sample from this pad while keeping its key assignment.");

    refreshStyles();
}

void DrumPadInspectorStrip::setDrumPad (const DrumPad* pad)
{
    hasPad = (pad != nullptr);
    if (pad != nullptr)
    {
        currentPad = *pad;
        if (! nameEditor.hasKeyboardFocus (true))
        {
            const juce::String display = ! pad->name.empty()
                                             ? juce::String (pad->name)
                                             : (pad->hasSample() ? pad->asset->displayName : juce::String {});
            nameEditor.setText (display, false);
        }
        nameEditor.setTextToShowWhenEmpty ("Slot " + juce::String (pad->slotIndex + 1), kTextDim);
        gainSlider.setValue (pad->gainDb, juce::dontSendNotification);
        pitchSlider.setValue (pad->pitchSemitones, juce::dontSendNotification);
        attackKnob.setValue (pad->adsr.attackMs, false);
        decayKnob.setValue (pad->adsr.decayMs, false);
        sustainKnob.setValue (pad->adsr.sustain, false);
        releaseKnob.setValue (pad->adsr.releaseMs, false);
    }
    refreshStyles();
    repaint();
}

void DrumPadInspectorStrip::setLearnActive (bool active)
{
    learnActive = active;
    refreshStyles();
}

void DrumPadInspectorStrip::focusNameEditor()
{
    nameEditor.grabKeyboardFocus();
    nameEditor.selectAll();
}

void DrumPadInspectorStrip::emitEdit()
{
    if (hasPad && onPadEdited)
        onPadEdited (currentPad);
}

void DrumPadInspectorStrip::refreshStyles()
{
    styleBtn (reverseBtn, currentPad.reverse);
    styleBtn (holdBtn, currentPad.playbackBehavior == ChopPlaybackBehavior::Hold);
    styleBtn (triggerBtn, currentPad.playbackBehavior == ChopPlaybackBehavior::Trigger);

    styleBtn (chokeNoneBtn, currentPad.chokeGroup == ChokeGroup::None);
    styleBtn (chokeABtn, currentPad.chokeGroup == ChokeGroup::A, kChokeGreenBg, kChokeGreen);
    styleBtn (chokeBBtn, currentPad.chokeGroup == ChokeGroup::B, kChokeGreenBg, kChokeGreen);

    styleBtn (learnKeyBtn, learnActive);
    styleBtn (clearSlotBtn, false);
    clearSlotBtn.setEnabled (hasPad && currentPad.hasSample());
}

void DrumPadInspectorStrip::paint (juce::Graphics& g)
{
    const auto rf = getLocalBounds().toFloat();
    g.setColour (kStripBg);
    g.fillRoundedRectangle (rf, 7.0f);
    g.setColour (kBorder);
    g.drawRoundedRectangle (rf.reduced (0.5f), 7.0f, 1.0f);

    // Selected pad badge on the far left
    const auto badge = juce::Rectangle<float> (12.0f, 10.0f, 68.0f, rf.getHeight() - 20.0f);
    g.setColour (kAccentSoft);
    g.fillRoundedRectangle (badge, 6.0f);
    g.setColour (kAccent);
    g.drawRoundedRectangle (badge.reduced (0.5f), 6.0f, 1.0f);

    g.setFont (juce::Font (juce::FontOptions (9.5f).withStyle ("Bold")));
    g.setColour (kTextMuted);
    g.drawText ("DRUM", badge.withHeight (20.0f).toNearestInt(), juce::Justification::centred, false);

    g.setFont (juce::Font (juce::FontOptions (18.0f).withStyle ("Bold")));
    g.setColour (kTextPrimary);
    const juce::String noteStr = hasPad ? juce::MidiMessage::getMidiNoteName (currentPad.assignedNote, true, true, 3) : "--";
    g.drawText (noteStr, badge.toNearestInt(), juce::Justification::centred, false);

    g.setFont (juce::Font (juce::FontOptions (9.5f)));
    g.setColour (kAccent);
    const juce::String subStr = (hasPad && currentPad.hasSample())
                                    ? (currentPad.name.empty() ? currentPad.asset->displayName : juce::String (currentPad.name))
                                    : ("Slot " + juce::String (hasPad ? currentPad.slotIndex + 1 : 0));
    g.drawText (subStr, badge.withTop (badge.getBottom() - 20.0f).toNearestInt(), juce::Justification::centred, true);

    // Section captions above control groups
    g.setColour (kTextDim);
    g.setFont (juce::Font (juce::FontOptions (9.5f).withStyle ("Bold")));
    g.drawText ("PAD NAME", nameEditor.getX(), 10, nameEditor.getWidth(), 12, juce::Justification::centredLeft, false);
    g.drawText ("GAIN", gainSlider.getX(), 10, gainSlider.getWidth(), 12, juce::Justification::centredLeft, false);
    g.drawText ("PITCH", pitchSlider.getX(), 10, pitchSlider.getWidth(), 12, juce::Justification::centredLeft, false);
    g.drawText ("ADSR ENVELOPE", attackKnob.getX(), 10, 190, 12, juce::Justification::centredLeft, false);
    g.drawText ("PLAYBACK & CHOKE", reverseBtn.getX(), 10, 260, 12, juce::Justification::centredLeft, false);
    g.drawText ("CHOKE GROUP", chokeNoneBtn.getX(), chokeNoneBtn.getBottom() + 2, 114, 12, juce::Justification::centredLeft, false);
    g.drawText ("KEY MAP", learnKeyBtn.getX(), 10, 180, 12, juce::Justification::centredLeft, false);
}

void DrumPadInspectorStrip::resized()
{
    const int cy = 28;
    const int ctrlH = 28;

    nameEditor.setBounds (90, cy, 118, ctrlH);
    gainSlider.setBounds (216, cy, 74, ctrlH);
    pitchSlider.setBounds (298, cy, 74, ctrlH);

    const int kw = 42;
    const int kh = 54;
    const int ky = 22;
    attackKnob.setBounds (382, ky, kw, kh);
    decayKnob.setBounds (428, ky, kw, kh);
    sustainKnob.setBounds (474, ky, kw, kh);
    releaseKnob.setBounds (520, ky, kw, kh);

    int x = 572;
    reverseBtn.setBounds (x, cy, 58, ctrlH); x += 64;
    holdBtn.setBounds (x, cy, 42, ctrlH);    x += 42;
    triggerBtn.setBounds (x, cy, 52, ctrlH); x += 58;

    chokeNoneBtn.setBounds (x, cy, 46, ctrlH); x += 46;
    chokeABtn.setBounds (x, cy, 30, ctrlH);    x += 30;
    chokeBBtn.setBounds (x, cy, 30, ctrlH);    x += 40;

    learnKeyBtn.setBounds (x, cy, 80, ctrlH);  x += 86;
    clearSlotBtn.setBounds (x, cy, 74, ctrlH);
}