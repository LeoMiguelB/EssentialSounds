#include "ui/Toolbar.h"

namespace
{
constexpr uint32_t kBgColour = 0xff16181d;
constexpr uint32_t kBorderColour = 0xff323744;
constexpr uint32_t kControlBgColour = 0xff1e222a;
constexpr uint32_t kControlHoverColour = 0xff282d38;
constexpr uint32_t kControlDownColour = 0xff1b2029;
constexpr uint32_t kTextPrimaryColour = 0xffd7dce6;
constexpr uint32_t kTextMutedColour = 0xff8b93a6;

constexpr uint32_t kAccentFillColour = 0xff223a47;
constexpr uint32_t kAccentBorderColour = 0xff5ec2e6;
constexpr uint32_t kAccentTextColour = 0xff5ec2e6;

constexpr uint32_t kArmFillColour = 0xff472426;
constexpr uint32_t kArmBorderColour = 0xffe65e65;
constexpr uint32_t kArmTextColour = 0xfff0787e;

constexpr uint32_t kPlayFillColour = 0xff1f3b2e;
constexpr uint32_t kPlayBorderColour = 0xff4fd18b;
constexpr uint32_t kPlayTextColour = 0xff62e09c;
} // namespace

Toolbar::SegmentButton::SegmentButton (const juce::String& name)
    : juce::Button (name)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Toolbar::SegmentButton::setActive (bool shouldBeActive)
{
    if (active != shouldBeActive)
    {
        active = shouldBeActive;
        repaint();
    }
}

void Toolbar::SegmentButton::setAccentColours (juce::Colour fill, juce::Colour border, juce::Colour text)
{
    activeFill = fill;
    activeBorder = border;
    activeText = text;
    repaint();
}

void Toolbar::SegmentButton::paintButton (juce::Graphics& g,
                                          bool shouldDrawButtonAsHighlighted,
                                          bool shouldDrawButtonAsDown)
{
    auto bounds = getLocalBounds().toFloat().reduced (0.5f);

    juce::Colour bg (kControlBgColour);
    juce::Colour border (kBorderColour);
    juce::Colour text (kTextPrimaryColour);

    if (active)
    {
        bg = shouldDrawButtonAsDown ? activeFill.darker (0.15f)
                                    : (shouldDrawButtonAsHighlighted ? activeFill.brighter (0.1f) : activeFill);
        border = activeBorder;
        text = activeText;
    }
    else if (shouldDrawButtonAsDown)
    {
        bg = juce::Colour (kControlDownColour);
    }
    else if (shouldDrawButtonAsHighlighted)
    {
        bg = juce::Colour (kControlHoverColour);
    }

    g.setColour (bg);
    g.fillRoundedRectangle (bounds, 4.0f);

    g.setColour (border);
    g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

    g.setColour (text);
    g.setFont (juce::Font (juce::FontOptions (11.5f, active ? juce::Font::bold : juce::Font::plain)));
    g.drawText (getButtonText(), getLocalBounds(), juce::Justification::centred, false);
}

Toolbar::Toolbar()
{
    armButton.setAccentColours (juce::Colour (kArmFillColour),
                                juce::Colour (kArmBorderColour),
                                juce::Colour (kArmTextColour));
    playButton.setAccentColours (juce::Colour (kPlayFillColour),
                                 juce::Colour (kPlayBorderColour),
                                 juce::Colour (kPlayTextColour));

    chopModeButton.onClick = [this]
    {
        setPlaybackMode (PlaybackMode::Chop);
        if (onPlaybackModeChanged)
            onPlaybackModeChanged (playbackMode);
    };

    keyboardModeButton.onClick = [this]
    {
        setPlaybackMode (PlaybackMode::Keyboard);
        if (onPlaybackModeChanged)
            onPlaybackModeChanged (playbackMode);
    };

    armButton.onClick = [this]
    {
        setArmed (! armed);
        if (onArmedToggled)
            onArmedToggled (armed);
    };

    setSlicerButton.onClick = [this]
    {
        if (onSetSlicerClicked)
            onSetSlicerClicked();
    };
    warpLockButton.onClick = [this]
    {
        setWarpLocked (! warpLocked);
        if (onWarpLockToggled)
            onWarpLockToggled (warpLocked);
    };
    velocityButton.onClick = [this]
    {
        setVelocitySensitive (! velocitySensitive);
        if (onVelocitySensitiveToggled)
            onVelocitySensitiveToggled (velocitySensitive);
    };

    varispeedButton.onClick = [this]
    {
        stretchSettings.algorithm = StretchAlgorithm::Varispeed;
        updateButtonStates();
        if (onStretchAlgorithmChanged)
            onStretchAlgorithmChanged (stretchSettings.algorithm);
    };

    spectralButton.onClick = [this]
    {
        stretchSettings.algorithm = StretchAlgorithm::Spectral;
        updateButtonStates();
        if (onStretchAlgorithmChanged)
            onStretchAlgorithmChanged (stretchSettings.algorithm);
    };

    playButton.onClick = [this]
    {
        if (onPlayClicked)
            onPlayClicked();
    };

    stopButton.onClick = [this]
    {
        if (onStopClicked)
            onStopClicked();
    };

    loopButton.onClick = [this]
    {
        setLooping (! looping);
        if (onLoopToggled)
            onLoopToggled (looping);
    };

    stretchLabel.setText ("STRETCH", juce::dontSendNotification);
    stretchLabel.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    stretchLabel.setColour (juce::Label::textColourId, juce::Colour (kTextMutedColour));
    stretchLabel.setJustificationType (juce::Justification::centredRight);

    ratioLabel.setText ("1.00x", juce::dontSendNotification);
    ratioLabel.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::plain)));
    ratioLabel.setColour (juce::Label::backgroundColourId, juce::Colour (kControlBgColour));
    ratioLabel.setColour (juce::Label::outlineColourId, juce::Colour (kBorderColour));
    ratioLabel.setColour (juce::Label::textColourId, juce::Colour (kTextPrimaryColour));
    bpmLabel.setText ("BPM", juce::dontSendNotification);
    bpmLabel.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    bpmLabel.setColour (juce::Label::textColourId, juce::Colour (kTextMutedColour));
    bpmLabel.setJustificationType (juce::Justification::centredRight);

    bpmSlider.setSliderStyle (juce::Slider::IncDecButtons);
    bpmSlider.setRange (20.0, 300.0, 0.5);
    bpmSlider.setValue (120.0, juce::dontSendNotification);
    bpmSlider.setNumDecimalPlacesToDisplay (1);
    bpmSlider.setDoubleClickReturnValue (true, 120.0);
    bpmSlider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (kControlBgColour));
    bpmSlider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (kBorderColour));
    bpmSlider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (kTextPrimaryColour));
    bpmSlider.onValueChange = [this]
    {
        if (onSampleBpmChanged)
            onSampleBpmChanged (bpmSlider.getValue());
    };

    syncBpmButton.setTooltip ("Match sample tempo to DAW BPM (ratio = DAW BPM / Sample BPM)");
    syncBpmButton.onClick = [this]
    {
        if (onSyncToDawClicked)
            onSyncToDawClicked();
    };

    pitchLabel.setText ("PITCH", juce::dontSendNotification);
    pitchLabel.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    pitchLabel.setColour (juce::Label::textColourId, juce::Colour (kTextMutedColour));
    pitchLabel.setJustificationType (juce::Justification::centredRight);

    pitchSlider.setSliderStyle (juce::Slider::IncDecButtons);
    pitchSlider.setRange (-24.0, 24.0, 1.0);
    pitchSlider.setValue (0.0, juce::dontSendNotification);
    pitchSlider.setTextValueSuffix (" st");
    pitchSlider.setDoubleClickReturnValue (true, 0.0);
    pitchSlider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (kControlBgColour));
    pitchSlider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (kBorderColour));
    pitchSlider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (kTextPrimaryColour));
    pitchSlider.onValueChange = [this]
    {
        stretchSettings.pitchSemitones = static_cast<float> (pitchSlider.getValue());
        if (onGlobalPitchChanged)
            onGlobalPitchChanged (stretchSettings.pitchSemitones);
    };

    ratioLabel.setJustificationType (juce::Justification::centred);

    for (auto* c : std::initializer_list<juce::Component*> {
             &chopModeButton,
             &keyboardModeButton,
             &armButton,
             &setSlicerButton,
             &warpLockButton,
             &velocityButton,
             &bpmLabel,
             &bpmSlider,
             &syncBpmButton,
             &pitchLabel,
             &pitchSlider,
             &stretchLabel,
             &ratioLabel,
             &varispeedButton,
             &spectralButton,
             &playButton,
             &stopButton,
             &loopButton })
    {
        addAndMakeVisible (c);
    }

    chopModeButton.setTooltip ("Chop Mode: each key triggers its own chop slice (Tab to toggle).");
    keyboardModeButton.setTooltip ("Keyboard Mode: play the selected chop chromatically across the keyboard (auto-disarms Live Slice).");
    armButton.setTooltip ("Arm / Live Slice (Ctrl+R): play the track and tap keys to drop chop markers at the live playhead.");
    setSlicerButton.setTooltip ("Set Slicer (Ctrl+G): slice by BPM-locked bars/beats or equal count (single-step undo).");
    warpLockButton.setTooltip ("Lock inline Beat / Warp Grid flags on the timeline ruler to prevent accidental drags.");
    velocityButton.setTooltip ("Velocity sensitivity: ON uses key velocity; OFF plays every chop at constant full volume.");
    bpmSlider.setTooltip ("Sample BPM used by Set Slicer bar/beat divisions and DAW tempo Sync (double-click resets to 120).");
    pitchSlider.setTooltip ("Global pitch shift in semitones for all chops (-24 to +24 st; double-click resets to 0).");
    ratioLabel.setTooltip ("Current global time-stretch ratio (1.00x = original speed).");
    varispeedButton.setTooltip ("Varispeed: classic tape/MPC resampling where pitch changes speed.");
    spectralButton.setTooltip ("Spectral (Signalsmith Stretch): changes pitch while keeping chop length consistent.");
    playButton.setTooltip ("Play source track (Space toggles Play / Stop).");
    stopButton.setTooltip ("Stop source track, silence all playing chops, and reset playhead to 0:00 (Space / Enter).");
    loopButton.setTooltip ("Loop source track playback (Ctrl+L).");

    updateButtonStates();
}

void Toolbar::setPlaybackMode (PlaybackMode mode)
{
    playbackMode = mode;
    updateButtonStates();
}

void Toolbar::setArmed (bool shouldBeArmed)
{
    armed = shouldBeArmed;
    updateButtonStates();
}

void Toolbar::setStretchSettings (const StretchSettings& settings)
{
    stretchSettings = settings;
    ratioLabel.setText (juce::String (stretchSettings.ratio, 2) + "x", juce::dontSendNotification);
    pitchSlider.setValue (static_cast<double> (stretchSettings.pitchSemitones), juce::dontSendNotification);
    updateButtonStates();
}

void Toolbar::setSampleBpm (double bpm)
{
    bpmSlider.setValue (bpm, juce::dontSendNotification);
}

void Toolbar::setHostBpm (double bpm)
{
    if (std::abs (hostBpm - bpm) < 0.05)
        return;

    hostBpm = bpm;
    if (hostBpm > 0.0)
    {
        syncBpmButton.setButtonText ("Sync " + juce::String (juce::roundToInt (hostBpm)));
        syncBpmButton.setEnabled (true);
    }
    else
    {
        syncBpmButton.setButtonText ("Sync");
        syncBpmButton.setEnabled (false);
    }
}

void Toolbar::setVelocitySensitive (bool enabled)
{
    velocitySensitive = enabled;
    velocityButton.setButtonText (enabled ? "Vel: ON" : "Vel: OFF");
    velocityButton.setActive (enabled);
}

void Toolbar::setPlaying (bool shouldBePlaying)
{
    playing = shouldBePlaying;
    updateButtonStates();
}

void Toolbar::setLooping (bool shouldBeLooping)
{
    looping = shouldBeLooping;
    updateButtonStates();
}

void Toolbar::setWarpLocked (bool locked)
{
    warpLocked = locked;
    warpLockButton.setButtonText (locked ? "Warp Lock: ON" : "Warp Lock: OFF");
    warpLockButton.setActive (locked);
}

void Toolbar::updateButtonStates()
{
    chopModeButton.setActive (playbackMode == PlaybackMode::Chop);
    keyboardModeButton.setActive (playbackMode == PlaybackMode::Keyboard);
    armButton.setActive (armed);

    varispeedButton.setActive (stretchSettings.algorithm == StretchAlgorithm::Varispeed);
    spectralButton.setActive (stretchSettings.algorithm == StretchAlgorithm::Spectral);

    playButton.setActive (playing);
    loopButton.setActive (looping);
}

void Toolbar::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (kBgColour));

    // Bottom border
    g.setColour (juce::Colour (kBorderColour));
    g.fillRect (0, getHeight() - 1, getWidth(), 1);
}

void Toolbar::resized()
{
    auto area = getLocalBounds().reduced (10, 8);
    constexpr int kGap = 6;
    constexpr int kGroupGap = 14;

    // Left group
    auto left = area;
    chopModeButton.setBounds (left.removeFromLeft (86));
    left.removeFromLeft (2);
    keyboardModeButton.setBounds (left.removeFromLeft (104));
    modeGroupBounds = chopModeButton.getBounds().getUnion (keyboardModeButton.getBounds());

    left.removeFromLeft (kGroupGap);
    armButton.setBounds (left.removeFromLeft (108));
    left.removeFromLeft (kGap);
    setSlicerButton.setBounds (left.removeFromLeft (78));
    left.removeFromLeft (kGap);
    warpLockButton.setBounds (left.removeFromLeft (98));
    left.removeFromLeft (kGap);
    velocityButton.setBounds (left.removeFromLeft (60));

    // Right group: Transport
    auto right = area;
    loopButton.setBounds (right.removeFromRight (54));
    right.removeFromRight (kGap);
    stopButton.setBounds (right.removeFromRight (54));
    right.removeFromRight (kGap);
    playButton.setBounds (right.removeFromRight (54));

    // Middle-right group: Stretch
    right.removeFromRight (kGroupGap);
    spectralButton.setBounds (right.removeFromRight (66));
    right.removeFromRight (2);
    varispeedButton.setBounds (right.removeFromRight (72));
    stretchGroupBounds = varispeedButton.getBounds().getUnion (spectralButton.getBounds());
    right.removeFromRight (kGap);
    ratioLabel.setBounds (right.removeFromRight (52));
    right.removeFromRight (kGap);
    stretchLabel.setBounds (right.removeFromRight (50));
    right.removeFromRight (kGroupGap);
    pitchSlider.setBounds (right.removeFromRight (88));
    right.removeFromRight (4);
    pitchLabel.setBounds (right.removeFromRight (38));
    right.removeFromRight (kGroupGap);
    syncBpmButton.setBounds (right.removeFromRight (64));
    right.removeFromRight (4);
    bpmSlider.setBounds (right.removeFromRight (84));
    right.removeFromRight (4);
    bpmLabel.setBounds (right.removeFromRight (28));
}
