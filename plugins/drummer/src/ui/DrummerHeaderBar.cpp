#include "ui/DrummerHeaderBar.h"

namespace
{
const juce::Colour kHeaderBg    { 0xff1e2128 };
const juce::Colour kPillBg      { 0xff16181d };
const juce::Colour kAltPillBg   { 0xff242832 };
const juce::Colour kBorder      { 0xff323744 };
const juce::Colour kAccent      { 0xff44c78a };
const juce::Colour kAccentSoft  { 0xff1d3d32 };
const juce::Colour kTextPrimary { 0xfff2f4f8 };
const juce::Colour kTextMuted   { 0xff9aa3b5 };
const juce::Colour kTextDim     { 0xff6b7385 };

void styleBtn (juce::TextButton& btn, bool active)
{
    btn.setColour (juce::TextButton::buttonColourId, active ? kAccentSoft : kAltPillBg);
    btn.setColour (juce::TextButton::buttonOnColourId, kAccentSoft);
    btn.setColour (juce::TextButton::textColourOffId, active ? kAccent : kTextMuted);
    btn.setColour (juce::TextButton::textColourOnId, kAccent);
}
} // namespace

DrummerHeaderBar::DrummerHeaderBar()
{
    loadPadBtn.onClick = [this]() { if (onLoadPadClicked) onLoadPadClicked(); };
    velBtn.onClick = [this]()
    {
        velocitySensitive = ! velocitySensitive;
        refreshStyles();
        if (onVelocityToggled)
            onVelocityToggled (velocitySensitive);
    };
    midiBtn.onClick   = [this]() { if (onInputViewModeChanged) onInputViewModeChanged (InputViewMode::MidiPiano); };
    qwertyBtn.onClick = [this]() { if (onInputViewModeChanged) onInputViewModeChanged (InputViewMode::Qwerty); };
    k25Btn.onClick    = [this]() { if (onMidiKeyCountChanged) onMidiKeyCountChanged (25); };
    k49Btn.onClick    = [this]() { if (onMidiKeyCountChanged) onMidiKeyCountChanged (49); };
    k61Btn.onClick    = [this]() { if (onMidiKeyCountChanged) onMidiKeyCountChanged (61); };
    k88Btn.onClick    = [this]() { if (onMidiKeyCountChanged) onMidiKeyCountChanged (88); };

    for (auto* b : { &loadPadBtn, &velBtn, &midiBtn, &qwertyBtn, &k25Btn, &k49Btn, &k61Btn, &k88Btn })
        addAndMakeVisible (b);

    loadPadBtn.setTooltip ("Open your OS file picker to load a WAV, FLAC, MP3, or AIFF one-shot onto the selected pad.");
    velBtn.setTooltip ("Velocity sensitivity: ON uses key velocity; OFF plays every pad at constant full volume.");
    midiBtn.setTooltip ("Show the MIDI piano keyboard view.");
    qwertyBtn.setTooltip ("Show the dedicated computer (QWERTY) keyboard view.");
    k25Btn.setTooltip ("Display 25 keys in MIDI Piano view.");
    k49Btn.setTooltip ("Display 49 keys in MIDI Piano view.");
    k61Btn.setTooltip ("Display 61 keys in MIDI Piano view.");
    k88Btn.setTooltip ("Display 88 keys in MIDI Piano view.");

    refreshStyles();
}

void DrummerHeaderBar::setLoadedCount (int count)
{
    loadedCount = count;
    repaint();
}

void DrummerHeaderBar::setVelocitySensitive (bool enabled)
{
    velocitySensitive = enabled;
    velBtn.setButtonText (enabled ? "Vel: ON" : "Vel: OFF");
    refreshStyles();
}

void DrummerHeaderBar::setInputViewConfig (const InputViewConfig& config)
{
    viewConfig = config;
    const bool showCounts = (viewConfig.mode == InputViewMode::MidiPiano);
    k25Btn.setVisible (showCounts);
    k49Btn.setVisible (showCounts);
    k61Btn.setVisible (showCounts);
    k88Btn.setVisible (showCounts);
    refreshStyles();
    resized();
    repaint();
}

void DrummerHeaderBar::refreshStyles()
{
    styleBtn (loadPadBtn, false);
    styleBtn (velBtn, velocitySensitive);
    styleBtn (midiBtn, viewConfig.mode == InputViewMode::MidiPiano);
    styleBtn (qwertyBtn, viewConfig.mode == InputViewMode::Qwerty);
    styleBtn (k25Btn, viewConfig.midiKeyCount == 25);
    styleBtn (k49Btn, viewConfig.midiKeyCount == 49);
    styleBtn (k61Btn, viewConfig.midiKeyCount == 61);
    styleBtn (k88Btn, viewConfig.midiKeyCount == 88);
}

void DrummerHeaderBar::resized()
{
    const int h = 28;
    const int y = (getHeight() - h) / 2;

    loadPadBtn.setBounds (132, y, 76, h);

    int rx = getWidth() - 14;
    if (viewConfig.mode == InputViewMode::MidiPiano)
    {
        const int kw = 32;
        rx -= kw; k88Btn.setBounds (rx, y, kw, h);
        rx -= kw; k61Btn.setBounds (rx, y, kw, h);
        rx -= kw; k49Btn.setBounds (rx, y, kw, h);
        rx -= kw; k25Btn.setBounds (rx, y, kw, h);
        rx -= 10;
    }

    rx -= 64; qwertyBtn.setBounds (rx, y, 64, h);
    rx -= 78; midiBtn.setBounds (rx, y, 78, h);
    rx -= 10;
    rx -= 68; velBtn.setBounds (rx, y, 68, h);
}

void DrummerHeaderBar::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds();
    const int cy = bounds.getCentreY();

    g.fillAll (kHeaderBg);
    g.setColour (kBorder);
    g.fillRect (0, bounds.getBottom() - 1, bounds.getWidth(), 1);

    // 2x2 pad badge mark
    const auto badge = juce::Rectangle<float> (14.0f, static_cast<float> (cy - 14), 28.0f, 28.0f);
    g.setColour (kPillBg);
    g.fillRoundedRectangle (badge, 6.0f);
    g.setColour (kBorder);
    g.drawRoundedRectangle (badge.reduced (0.5f), 6.0f, 1.0f);

    const float px = badge.getX() + 6.0f;
    const float py = badge.getY() + 6.0f;
    g.setColour (kAccent);
    g.fillRoundedRectangle (px, py, 7.0f, 7.0f, 1.5f);
    g.setColour (juce::Colour (0xff5ec2e6));
    g.fillRoundedRectangle (px + 9.0f, py, 7.0f, 7.0f, 1.5f);
    g.fillRoundedRectangle (px, py + 9.0f, 7.0f, 7.0f, 1.5f);
    g.setColour (kTextMuted);
    g.fillRoundedRectangle (px + 9.0f, py + 9.0f, 7.0f, 7.0f, 1.5f);

    g.setColour (kTextPrimary);
    g.setFont (juce::Font (juce::FontOptions (13.0f).withStyle ("Bold")));
    g.drawText ("DRUMMER", 52, cy - 13, 76, 14, juce::Justification::centredLeft, false);

    g.setColour (kTextDim);
    g.setFont (juce::Font (juce::FontOptions (10.0f).withStyle ("Bold")));
    g.drawText ("CLAP", 52, cy + 1, 76, 12, juce::Justification::centredLeft, false);

    const auto pill = juce::Rectangle<float> (static_cast<float> (loadPadBtn.getRight() + 12),
                                              static_cast<float> (cy - 13), 132.0f, 26.0f);
    g.setColour (kPillBg);
    g.fillRoundedRectangle (pill, 5.0f);
    g.setColour (kBorder);
    g.drawRoundedRectangle (pill.reduced (0.5f), 5.0f, 1.0f);
    g.setColour (kTextMuted);
    g.setFont (juce::Font (juce::FontOptions (10.5f).withStyle ("Bold")));
    g.drawText (juce::String (loadedCount) + " / 16 PADS LOADED", pill.toNearestInt(), juce::Justification::centred, false);
}
