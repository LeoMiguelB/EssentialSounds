#include "ui/ChopInspectorStrip.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr juce::uint32 kPanelBg       = 0xFF1E2128;
constexpr juce::uint32 kPanelBorder   = 0xFF323744;
constexpr juce::uint32 kCardBg        = 0xFF16191F;
constexpr juce::uint32 kDivider       = 0xFF2B303B;
constexpr juce::uint32 kTextPrimary   = 0xFFE6E9EF;
constexpr juce::uint32 kTextSecondary = 0xFF8B93A7;
constexpr juce::uint32 kTextMuted     = 0xFF5D6577;
constexpr juce::uint32 kAccent        = 0xFF4DA3FF;
constexpr juce::uint32 kAccentBg      = 0xFF22344B;
constexpr juce::uint32 kWarnAccent    = 0xFFF5A623;
constexpr juce::uint32 kWarnBg        = 0xFF3D2E16;
constexpr juce::uint32 kBtnOffBg      = 0xFF252933;
constexpr juce::uint32 kBtnOffBorder  = 0xFF3A4050;
} // namespace

ChopInspectorStrip::ChopInspectorStrip()
{
    auto setupReadoutLabel = [this] (juce::Label& lbl)
    {
        lbl.setJustificationType (juce::Justification::centredLeft);
        lbl.setFont (juce::FontOptions (11.5f).withStyle ("Bold"));
        lbl.setColour (juce::Label::textColourId, juce::Colour (kTextPrimary));
        addAndMakeVisible (lbl);
    };
    setupReadoutLabel (startValueLabel);
    setupReadoutLabel (endValueLabel);

    auto setupCompactSlider = [this] (juce::Slider& s, double minV, double maxV, double step, const juce::String& suffix)
    {
        s.setSliderStyle (juce::Slider::LinearBar);
        s.setTextBoxStyle (juce::Slider::TextBoxAbove, false, 64, 16);
        s.setRange (minV, maxV, step);
        s.setTextValueSuffix (suffix);
        s.setColour (juce::Slider::backgroundColourId, juce::Colour (kCardBg));
        s.setColour (juce::Slider::trackColourId, juce::Colour (kAccent));
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colour (kTextPrimary));
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (kPanelBorder));
        addAndMakeVisible (s);
    };

    setupCompactSlider (gainSlider, -24.0, 12.0, 0.1, " dB");
    gainSlider.onValueChange = [this]
    {
        if (! hasChop)
            return;
        currentChop.gainDb = static_cast<float> (gainSlider.getValue());
        notifyChopEdited();
    };

    setupCompactSlider (pitchSlider, -24.0, 24.0, 0.1, " st");
    pitchSlider.onValueChange = [this]
    {
        if (! hasChop)
            return;
        currentChop.pitchSemitones = static_cast<float> (pitchSlider.getValue());
        notifyChopEdited();
    };

    for (auto* knob : { &attackKnob, &decayKnob, &sustainKnob, &releaseKnob })
        addAndMakeVisible (*knob);

    attackKnob.onValueChanged = [this] (double val)
    {
        if (! hasChop)
            return;
        currentChop.adsr.attackMs = static_cast<float> (val);
        notifyChopEdited();
    };

    decayKnob.onValueChanged = [this] (double val)
    {
        if (! hasChop)
            return;
        currentChop.adsr.decayMs = static_cast<float> (val);
        notifyChopEdited();
    };

    sustainKnob.onValueChanged = [this] (double val)
    {
        if (! hasChop)
            return;
        currentChop.adsr.sustain = static_cast<float> (val);
        notifyChopEdited();
    };

    releaseKnob.onValueChanged = [this] (double val)
    {
        if (! hasChop)
            return;
        currentChop.adsr.releaseMs = static_cast<float> (val);
        notifyChopEdited();
    };

    for (auto* btn : { &reverseButton, &holdButton, &triggerButton, &monoButton, &polyButton,
                       &stopAtRegionButton, &playThroughButton,
                       &declickOffButton, &declickSoftButton, &declickSmoothButton,
                       &learnKeyButton })
        addAndMakeVisible (*btn);

    gainSlider.setTooltip ("Volume gain for all chops (-24 to +12 dB; double-click resets).");
    pitchSlider.setTooltip ("Fine tune pitch offset in semitones (-24 to +24 st; double-click resets).");
    attackKnob.setTooltip ("Envelope Attack (ms): drag up/down, Shift for fine control, double-click to reset.");
    decayKnob.setTooltip ("Envelope Decay (ms): time from peak down to Sustain level.");
    sustainKnob.setTooltip ("Envelope Sustain (0–1): held level while a note is down.");
    releaseKnob.setTooltip ("Envelope Release (ms): fade-out time after note ends.");
    reverseButton.setTooltip ("Reverse: play chops backward from End marker to Start marker.");
    holdButton.setTooltip ("Hold: chop stops (enters Release) as soon as you release the key.");
    triggerButton.setTooltip ("Trigger: one tap plays the chop through to its end (Stop / Enter silences early).");
    monoButton.setTooltip ("Mono: each new chop cleanly cuts off the previous chop (MPC-style).");
    polyButton.setTooltip ("Poly: multiple chops can overlap and play together.");
    stopAtRegionButton.setTooltip ("Region: stops playback at the chop's end marker.");
    playThroughButton.setTooltip ("Play Thru: keeps playing past the chop marker until the next note, Stop, or end of sample.");
    declickOffButton.setTooltip ("Declick Off: raw cut boundaries with no added edge fades.");
    declickSoftButton.setTooltip ("Declick Soft (default): ~5 ms fade-in and ~10 ms fade-out to remove pops/clicks.");
    declickSmoothButton.setTooltip ("Declick Smooth: ~15 ms fade-in and ~30 ms bleed fade-out past the chop marker.");
    learnKeyButton.setTooltip ("Learn Key: click, then press any key on the bottom piano to remap the selected chop (Esc cancels).");

    reverseButton.setClickingTogglesState (true);
    reverseButton.onClick = [this]
    {
        if (! hasChop)
            return;
        currentChop.reverse = reverseButton.getToggleState();
        updateToggleStyles();
        notifyChopEdited();
    };

    holdButton.onClick = [this]
    {
        if (! hasChop)
            return;
        currentChop.playbackBehavior = ChopPlaybackBehavior::Hold;
        updateToggleStyles();
        notifyChopEdited();
    };

    triggerButton.onClick = [this]
    {
        if (! hasChop)
            return;
        currentChop.playbackBehavior = ChopPlaybackBehavior::Trigger;
        updateToggleStyles();
        notifyChopEdited();
    };

    monoButton.onClick = [this]
    {
        if (! hasChop)
            return;
        currentChop.voiceMode = VoiceMode::Mono;
        updateToggleStyles();
        notifyChopEdited();
    };

    polyButton.onClick = [this]
    {
        if (! hasChop)
            return;
        currentChop.voiceMode = VoiceMode::Poly;
        updateToggleStyles();
        notifyChopEdited();
    };

    stopAtRegionButton.onClick = [this]
    {
        globalEndBehavior = ChopEndBehavior::StopAtRegion;
        updateToggleStyles();
        if (onGlobalEndBehaviorChanged)
            onGlobalEndBehaviorChanged (globalEndBehavior);
        repaint();
    };

    playThroughButton.onClick = [this]
    {
        globalEndBehavior = ChopEndBehavior::PlayThrough;
        updateToggleStyles();
        if (onGlobalEndBehaviorChanged)
            onGlobalEndBehaviorChanged (globalEndBehavior);
        repaint();
    };

    auto bindDeclick = [this] (juce::TextButton& btn, DeclickMode m)
    {
        btn.onClick = [this, m]
        {
            declickMode = m;
            updateToggleStyles();
            if (onDeclickModeChanged)
                onDeclickModeChanged (declickMode);
        };
    };
    bindDeclick (declickOffButton, DeclickMode::Off);
    bindDeclick (declickSoftButton, DeclickMode::Soft);
    bindDeclick (declickSmoothButton, DeclickMode::Smooth);

    learnKeyButton.setClickingTogglesState (true);
    learnKeyButton.onClick = [this]
    {
        learnActive = learnKeyButton.getToggleState();
        updateToggleStyles();
        if (onLearnKeyToggled)
            onLearnKeyToggled (learnActive);
    };

    updateReadouts();
    updateToggleStyles();
    updateControlsEnabled();
}

void ChopInspectorStrip::setChop (const Chop* chop, double sampleRate, PlaybackMode mode)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    currentMode = mode;

    if (chop == nullptr)
    {
        hasChop = false;
        updateReadouts();
        updateToggleStyles();
        updateControlsEnabled();
        repaint();
        return;
    }

    hasChop = true;
    currentChop = *chop;

    gainSlider.setValue (currentChop.gainDb, juce::dontSendNotification);
    pitchSlider.setValue (currentChop.pitchSemitones, juce::dontSendNotification);

    attackKnob.setValue (currentChop.adsr.attackMs, false);
    decayKnob.setValue (currentChop.adsr.decayMs, false);
    sustainKnob.setValue (currentChop.adsr.sustain, false);
    releaseKnob.setValue (currentChop.adsr.releaseMs, false);

    reverseButton.setToggleState (currentChop.reverse, juce::dontSendNotification);

    updateReadouts();
    updateToggleStyles();
    updateControlsEnabled();
    repaint();
}

void ChopInspectorStrip::setGlobalEndBehavior (ChopEndBehavior behavior)
{
    globalEndBehavior = behavior;
    updateToggleStyles();
    repaint();
}

void ChopInspectorStrip::setDeclickMode (DeclickMode mode)
{
    declickMode = mode;
    updateToggleStyles();
    repaint();
}

void ChopInspectorStrip::setLearnActive (bool active)
{
    learnActive = active;
    learnKeyButton.setToggleState (active, juce::dontSendNotification);
    updateToggleStyles();
    repaint();
}

void ChopInspectorStrip::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (kPanelBg));
    g.fillRoundedRectangle (bounds, 6.0f);

    g.setColour (juce::Colour (kPanelBorder));
    g.drawRoundedRectangle (bounds, 6.0f, 1.0f);

    // Dividers between sections
    g.setColour (juce::Colour (kDivider));
    for (const auto& r : { readoutsBounds, adsrBounds, playbackBounds, keyMapBounds })
    {
        if (! r.isEmpty())
            g.drawVerticalLine (r.getRight() + 4, 10.0f, static_cast<float> (getHeight() - 10));
    }

    // Section headers
    auto drawHeader = [&g] (const juce::Rectangle<int>& area, const juce::String& text)
    {
        if (area.isEmpty())
            return;
        g.setColour (juce::Colour (kTextSecondary));
        g.setFont (juce::FontOptions (9.5f).withStyle ("Bold"));
        g.drawText (text, area.getX(), area.getY() + 2, area.getWidth(), 14, juce::Justification::centredLeft, false);
    };

    drawHeader (readoutsBounds, "SLICE / TUNE");
    drawHeader (adsrBounds, "ENVELOPE (ADSR)");
    drawHeader (playbackBounds, "PLAYBACK & VOICING");
    drawHeader (keyMapBounds, "KEY MAP");
    drawHeader (stretchBounds, "END BEHAVIOR");

    // Static sub-labels for readouts
    if (! readoutsBounds.isEmpty())
    {
        g.setColour (juce::Colour (kTextMuted));
        g.setFont (juce::FontOptions (9.0f).withStyle ("Bold"));
        const int halfW = (readoutsBounds.getWidth() - 6) / 2;
        g.drawText ("START", readoutsBounds.getX(), readoutsBounds.getY() + 18, halfW, 12, juce::Justification::centredLeft, false);
        g.drawText ("END", readoutsBounds.getX() + halfW + 6, readoutsBounds.getY() + 18, halfW, 12, juce::Justification::centredLeft, false);
        g.drawText ("GAIN", readoutsBounds.getX(), readoutsBounds.getY() + 48, halfW, 12, juce::Justification::centredLeft, false);
        g.drawText ("PITCH", readoutsBounds.getX() + halfW + 6, readoutsBounds.getY() + 48, halfW, 12, juce::Justification::centredLeft, false);
    }

    // Declick sub-label under End Behavior buttons
    if (! stretchBounds.isEmpty())
    {
        g.setColour (juce::Colour (kTextMuted));
        g.setFont (juce::FontOptions (8.5f).withStyle ("Bold"));
        g.drawText ("DECLICK", stretchBounds.getX(), stretchBounds.getY() + 44, 52, 22, juce::Justification::centredLeft, false);
    }
}

void ChopInspectorStrip::resized()
{
    auto area = getLocalBounds().reduced (10, 6);

    badgeBounds = {};

    readoutsBounds = area.removeFromLeft (206);
    area.removeFromLeft (12);

    adsrBounds = area.removeFromLeft (256);
    area.removeFromLeft (12);

    playbackBounds = area.removeFromLeft (188);
    area.removeFromLeft (12);

    keyMapBounds = area.removeFromLeft (112);
    area.removeFromLeft (12);

    stretchBounds = area;

    // Readouts layout
    {
        const int halfW = (readoutsBounds.getWidth() - 6) / 2;
        const int x0 = readoutsBounds.getX();
        const int y0 = readoutsBounds.getY();

        startValueLabel.setBounds (x0, y0 + 29, halfW, 17);
        endValueLabel.setBounds (x0 + halfW + 6, y0 + 29, halfW, 17);

        gainSlider.setBounds (x0, y0 + 60, halfW, 18);
        pitchSlider.setBounds (x0 + halfW + 6, y0 + 60, halfW, 18);
    }

    // ADSR knobs layout
    {
        auto knobArea = adsrBounds.withTrimmedTop (18);
        const int knobW = knobArea.getWidth() / 4;
        attackKnob.setBounds (knobArea.removeFromLeft (knobW).reduced (2, 0));
        decayKnob.setBounds (knobArea.removeFromLeft (knobW).reduced (2, 0));
        sustainKnob.setBounds (knobArea.removeFromLeft (knobW).reduced (2, 0));
        releaseKnob.setBounds (knobArea.reduced (2, 0));
    }

    // Playback & Voicing toggles layout
    {
        auto pb = playbackBounds.withTrimmedTop (20);
        auto topRow = pb.removeFromTop (24);
        reverseButton.setBounds (topRow.removeFromLeft (60).reduced (1));
        topRow.removeFromLeft (6);
        const int halfSeg = topRow.getWidth() / 2;
        holdButton.setBounds (topRow.removeFromLeft (halfSeg).reduced (1));
        triggerButton.setBounds (topRow.reduced (1));

        pb.removeFromTop (6);
        auto botRow = pb.removeFromTop (24);
        const int halfVoice = botRow.getWidth() / 2;
        monoButton.setBounds (botRow.removeFromLeft (halfVoice).reduced (1));
        polyButton.setBounds (botRow.reduced (1));
    }

    // Key map button layout
    {
        auto km = keyMapBounds.withTrimmedTop (24);
        learnKeyButton.setBounds (km.removeFromTop (28).reduced (2, 1));
    }

    // End Behavior segmented toggle (Region | Play Thru) + Declick (Off | Soft | Smooth)
    {
        auto eb = stretchBounds.withTrimmedTop (18);
        auto topRow = eb.removeFromTop (24);
        const int halfEb = topRow.getWidth() / 2;
        stopAtRegionButton.setBounds (topRow.removeFromLeft (halfEb).reduced (1));
        playThroughButton.setBounds (topRow.reduced (1));

        eb.removeFromTop (4);
        auto dcRow = eb.removeFromTop (22).withTrimmedLeft (52);
        const int thirdW = dcRow.getWidth() / 3;
        declickOffButton.setBounds (dcRow.removeFromLeft (thirdW).reduced (1));
        declickSoftButton.setBounds (dcRow.removeFromLeft (thirdW).reduced (1));
        declickSmoothButton.setBounds (dcRow.reduced (1));
    }
}

void ChopInspectorStrip::notifyChopEdited()
{
    if (hasChop && onChopEdited)
        onChopEdited (currentChop);
}

void ChopInspectorStrip::updateControlsEnabled()
{
    gainSlider.setEnabled (hasChop);
    pitchSlider.setEnabled (hasChop);
    attackKnob.setEnabled (hasChop);
    decayKnob.setEnabled (hasChop);
    sustainKnob.setEnabled (hasChop);
    releaseKnob.setEnabled (hasChop);
    reverseButton.setEnabled (hasChop);
    holdButton.setEnabled (hasChop);
    triggerButton.setEnabled (hasChop);
    monoButton.setEnabled (hasChop);
    polyButton.setEnabled (hasChop);
    stopAtRegionButton.setEnabled (true);
    playThroughButton.setEnabled (true);
    declickOffButton.setEnabled (true);
    declickSoftButton.setEnabled (true);
    declickSmoothButton.setEnabled (true);
    learnKeyButton.setEnabled (hasChop);
}

void ChopInspectorStrip::updateReadouts()
{
    if (! hasChop)
    {
        startValueLabel.setText ("--", juce::dontSendNotification);
        endValueLabel.setText ("--", juce::dontSendNotification);
        return;
    }

    startValueLabel.setText (formatTime (currentChop.startSample, currentSampleRate), juce::dontSendNotification);
    endValueLabel.setText (formatTime (currentChop.endSample, currentSampleRate), juce::dontSendNotification);
    learnKeyButton.setButtonText (learnActive ? "Press Key..." : ("Learn " + noteNumberToName (currentChop.assignedNote)));
}

void ChopInspectorStrip::updateToggleStyles()
{
    auto styleBtn = [] (juce::TextButton& btn, bool active, juce::uint32 activeColor, juce::uint32 activeBg)
    {
        btn.setColour (juce::TextButton::buttonColourId, juce::Colour (active ? activeBg : kBtnOffBg));
        btn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (activeBg));
        btn.setColour (juce::TextButton::textColourOffId, juce::Colour (active ? activeColor : kTextSecondary));
        btn.setColour (juce::TextButton::textColourOnId, juce::Colour (activeColor));
    };

    const bool rev = hasChop && currentChop.reverse;
    const bool hold = hasChop && currentChop.playbackBehavior == ChopPlaybackBehavior::Hold;
    const bool trig = hasChop && currentChop.playbackBehavior == ChopPlaybackBehavior::Trigger;
    const bool mono = hasChop && currentChop.voiceMode == VoiceMode::Mono;
    const bool poly = hasChop && currentChop.voiceMode == VoiceMode::Poly;
    const bool stopRegion = (globalEndBehavior == ChopEndBehavior::StopAtRegion);
    const bool playThru = (globalEndBehavior == ChopEndBehavior::PlayThrough);

    styleBtn (reverseButton, rev, kAccent, kAccentBg);
    styleBtn (holdButton, hold, kAccent, kAccentBg);
    styleBtn (triggerButton, trig, kAccent, kAccentBg);
    styleBtn (monoButton, mono, kAccent, kAccentBg);
    styleBtn (polyButton, poly, kAccent, kAccentBg);
    styleBtn (stopAtRegionButton, stopRegion, kAccent, kAccentBg);
    styleBtn (playThroughButton, playThru, kAccent, kAccentBg);
    styleBtn (declickOffButton, declickMode == DeclickMode::Off, kAccent, kAccentBg);
    styleBtn (declickSoftButton, declickMode == DeclickMode::Soft, kAccent, kAccentBg);
    styleBtn (declickSmoothButton, declickMode == DeclickMode::Smooth, kAccent, kAccentBg);
    styleBtn (learnKeyButton, learnActive, kWarnAccent, kWarnBg);
    if (! hasChop)
        learnKeyButton.setButtonText ("Learn Key");
    else
        learnKeyButton.setButtonText (learnActive ? "Press Key..." : ("Learn " + noteNumberToName (currentChop.assignedNote)));
}

juce::String ChopInspectorStrip::formatTime (int sampleIndex, double sampleRate)
{
    const double seconds = std::max (0.0, static_cast<double> (sampleIndex) / sampleRate);
    const int mins = static_cast<int> (seconds / 60.0);
    const double rem = seconds - static_cast<double> (mins * 60);
    return juce::String::formatted ("%02d:%04.1f", mins, rem);
}

juce::String ChopInspectorStrip::noteNumberToName (int midiNote)
{
    static constexpr const char* kNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int clamped = std::clamp (midiNote, 0, 127);
    const int noteIdx = clamped % 12;
    const int octave = (clamped / 12) - 1;
    return juce::String (kNames[noteIdx]) + juce::String (octave);
}
