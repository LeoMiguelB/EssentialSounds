#include "ui/HeaderBar.h"

namespace
{
const juce::Colour kHeaderBg     { 0xff1e2128 };
const juce::Colour kPillBg       { 0xff16181d };
const juce::Colour kAltPillBg    { 0xff242832 };
const juce::Colour kBorder       { 0xff323744 };
const juce::Colour kAccent       { 0xff5ec2e6 };
const juce::Colour kAccentSoft   { 0xff223a47 };
const juce::Colour kTextPrimary  { 0xfff2f4f8 };
const juce::Colour kTextMuted    { 0xff9aa3b5 };
const juce::Colour kTextDim      { 0xff6b7385 };

juce::Font makeFont (float height, bool bold = false)
{
    auto options = juce::FontOptions (height);
    if (bold)
        options = options.withStyle ("Bold");
    return juce::Font (options);
}

void styleHeaderBtn (juce::TextButton& btn, bool active)
{
    btn.setColour (juce::TextButton::buttonColourId, active ? kAccentSoft : kAltPillBg);
    btn.setColour (juce::TextButton::buttonOnColourId, kAccentSoft);
    btn.setColour (juce::TextButton::textColourOffId, active ? kAccent : kTextMuted);
    btn.setColour (juce::TextButton::textColourOnId, kAccent);
}

int drawPill (juce::Graphics& g,
              int x,
              int centerY,
              int height,
              const juce::String& text,
              juce::Colour bg,
              juce::Colour border,
              juce::Colour textColour,
              const juce::Font& font,
              int paddingX = 10,
              int minWidth = 0)
{
    const auto textWidth = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, text)));
    const auto width = juce::jmax (minWidth, textWidth + paddingX * 2);
    const auto rect = juce::Rectangle<float> (static_cast<float> (x),
                                              static_cast<float> (centerY - height / 2),
                                              static_cast<float> (width),
                                              static_cast<float> (height));

    g.setColour (bg);
    g.fillRoundedRectangle (rect, 5.0f);
    g.setColour (border);
    g.drawRoundedRectangle (rect.reduced (0.5f), 5.0f, 1.0f);
    g.setColour (textColour);
    g.setFont (font);
    g.drawText (text, rect.toNearestInt(), juce::Justification::centred, false);

    return width;
}

int measurePillWidth (const juce::String& text, const juce::Font& font, int paddingX = 10, int minWidth = 0)
{
    const auto textWidth = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, text)));
    return juce::jmax (minWidth, textWidth + paddingX * 2);
}
} // namespace

HeaderBar::HeaderBar()
{
    loadFileBtn.onClick = [this]() { if (onLoadFileClicked) onLoadFileClicked(); };
    samplerModeBtn.onClick = [this]() { if (onAppModeChanged) onAppModeChanged (AppMode::Sampler); };
    drumsModeBtn.onClick   = [this]() { if (onAppModeChanged) onAppModeChanged (AppMode::Drums); };
    undoBtn.onClick = [this]() { if (onUndoClicked) onUndoClicked(); };
    redoBtn.onClick = [this]() { if (onRedoClicked) onRedoClicked(); };
    midiBtn.onClick = [this]() { if (onInputViewModeChanged) onInputViewModeChanged (InputViewMode::MidiPiano); };
    qwertyBtn.onClick = [this]() { if (onInputViewModeChanged) onInputViewModeChanged (InputViewMode::Qwerty); };
    k25Btn.onClick = [this]() { if (onMidiKeyCountChanged) onMidiKeyCountChanged (25); };
    k49Btn.onClick = [this]() { if (onMidiKeyCountChanged) onMidiKeyCountChanged (49); };
    k61Btn.onClick = [this]() { if (onMidiKeyCountChanged) onMidiKeyCountChanged (61); };
    k88Btn.onClick = [this]() { if (onMidiKeyCountChanged) onMidiKeyCountChanged (88); };
    spectrumBtn.onClick = [this]()
    {
        spectrumOpen = ! spectrumOpen;
        refreshButtonStyles();
        if (onSpectrumToggled)
            onSpectrumToggled (spectrumOpen);
    };

    for (auto* b : { &loadFileBtn, &samplerModeBtn, &drumsModeBtn, &undoBtn, &redoBtn, &midiBtn, &qwertyBtn, &k25Btn, &k49Btn, &k61Btn, &k88Btn, &spectrumBtn })
        addAndMakeVisible (b);

    undoBtn.setEnabled (false);
    redoBtn.setEnabled (false);
    refreshButtonStyles();
}

void HeaderBar::setAppMode (AppMode mode)
{
    if (appMode == mode)
        return;

    appMode = mode;
    spectrumBtn.setEnabled (appMode == AppMode::Sampler);
    refreshButtonStyles();
    repaint();
}

void HeaderBar::setFileName (const juce::String& name)
{
    if (fileName == name)
        return;

    fileName = name;
    repaint();
}

void HeaderBar::setKeyStatus (KeyStatus status, const juce::String& newKeyLabel)
{
    if (keyStatus == status && keyLabel == newKeyLabel)
        return;

    keyStatus = status;
    keyLabel = newKeyLabel;
    repaint();
}

void HeaderBar::setUndoRedoEnabled (bool canUndo, bool canRedo)
{
    undoBtn.setEnabled (canUndo);
    redoBtn.setEnabled (canRedo);
}

void HeaderBar::setInputViewConfig (const InputViewConfig& config)
{
    viewConfig = config;
    const bool showKeyCounts = (viewConfig.mode == InputViewMode::MidiPiano);
    k25Btn.setVisible (showKeyCounts);
    k49Btn.setVisible (showKeyCounts);
    k61Btn.setVisible (showKeyCounts);
    k88Btn.setVisible (showKeyCounts);
    refreshButtonStyles();
    resized();
    repaint();
}

void HeaderBar::setSpectrumOpen (bool open)
{
    spectrumOpen = open;
    refreshButtonStyles();
}

void HeaderBar::refreshButtonStyles()
{
    styleHeaderBtn (loadFileBtn, false);
    styleHeaderBtn (samplerModeBtn, appMode == AppMode::Sampler);
    styleHeaderBtn (drumsModeBtn, appMode == AppMode::Drums);
    styleHeaderBtn (undoBtn, false);
    styleHeaderBtn (redoBtn, false);
    styleHeaderBtn (midiBtn, viewConfig.mode == InputViewMode::MidiPiano);
    styleHeaderBtn (qwertyBtn, viewConfig.mode == InputViewMode::Qwerty);
    styleHeaderBtn (k25Btn, viewConfig.midiKeyCount == 25);
    styleHeaderBtn (k49Btn, viewConfig.midiKeyCount == 49);
    styleHeaderBtn (k61Btn, viewConfig.midiKeyCount == 61);
    styleHeaderBtn (k88Btn, viewConfig.midiKeyCount == 88);
    styleHeaderBtn (spectrumBtn, spectrumOpen && appMode == AppMode::Sampler);
}

juce::String HeaderBar::getKeyBadgeText() const
{
    switch (keyStatus)
    {
        case KeyStatus::Idle:      return "KEY: --";
        case KeyStatus::Analyzing: return "KEY: ...";
        case KeyStatus::Ready:     return keyLabel.isNotEmpty() ? "KEY: " + keyLabel : "KEY: --";
    }
    return "KEY: --";
}

void HeaderBar::resized()
{
    const int h = 28;
    const int y = (getHeight() - h) / 2;

    // Mode switch & native OS Load File button right after brand label
    samplerModeBtn.setBounds (122, y, 68, h);
    drumsModeBtn.setBounds (190, y, 60, h);
    loadFileBtn.setBounds (258, y, 72, h);

    int rx = getWidth() - 14;

    rx -= 96;
    spectrumBtn.setBounds (rx, y, 96, h);
    rx -= 10;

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

    rx -= 50; redoBtn.setBounds (rx, y, 50, h);
    rx -= 6;
    rx -= 50; undoBtn.setBounds (rx, y, 50, h);
}

void HeaderBar::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds();
    const int centerY = bounds.getCentreY();
    const int pillHeight = 26;
    const int gap = 8;

    g.fillAll (kHeaderBg);
    g.setColour (kBorder);
    g.fillRect (0, bounds.getBottom() - 1, bounds.getWidth(), 1);

    int leftX = 14;

    const auto badgeRect = juce::Rectangle<float> (static_cast<float> (leftX),
                                                   static_cast<float> (centerY - 14),
                                                   28.0f, 28.0f);
    g.setColour (juce::Colour (0xff16181d));
    g.fillRoundedRectangle (badgeRect, 6.0f);
    g.setColour (kBorder);
    g.drawRoundedRectangle (badgeRect.reduced (0.5f), 6.0f, 1.0f);

    // Mini Chopper mark matching assets/chopper-icon.png
    const float cx = badgeRect.getCentreX();
    const float cy = badgeRect.getCentreY();
    const float barW = 2.0f;
    // Left cyan slice bars
    g.setColour (juce::Colour (0xff5ec2e6));
    g.fillRoundedRectangle (cx - 10.0f, cy - 3.0f, barW, 6.0f, 1.0f);
    g.fillRoundedRectangle (cx - 7.0f,  cy - 6.0f, barW, 12.0f, 1.0f);
    g.fillRoundedRectangle (cx - 4.0f,  cy - 4.0f, barW, 8.0f, 1.0f);
    // Center white chop line + tiny cue flag
    g.setColour (kTextPrimary);
    g.fillRect (cx - 0.5f, cy - 9.0f, 1.0f, 18.0f);
    juce::Path flag;
    flag.addTriangle (cx + 0.5f, cy - 9.0f, cx + 4.0f, cy - 7.0f, cx + 0.5f, cy - 5.0f);
    g.fillPath (flag);
    // Right emerald slice bars (slightly elevated)
    g.setColour (juce::Colour (0xff44c78a));
    g.fillRoundedRectangle (cx + 2.0f, cy - 5.5f, barW, 9.0f, 1.0f);
    g.fillRoundedRectangle (cx + 5.0f, cy - 7.5f, barW, 13.0f, 1.0f);
    g.fillRoundedRectangle (cx + 8.0f, cy - 4.0f, barW, 6.5f, 1.0f);
    leftX += 38;

    const auto titleFont = makeFont (13.0f, true);
    const auto subFont = makeFont (10.0f, true);
    const int brandW = juce::jmax (static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (titleFont, "CHOPPER"))),
                                   static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (subFont, "CLAP")))) + 2;

    g.setColour (kTextPrimary);
    g.setFont (titleFont);
    g.drawText ("CHOPPER", leftX, centerY - 13, brandW, 14, juce::Justification::centredLeft, false);

    g.setColour (kTextDim);
    g.setFont (subFont);
    g.drawText ("CLAP", leftX, centerY + 1, brandW, 12, juce::Justification::centredLeft, false);
    leftX = loadFileBtn.getRight() + 12;

    const int maxLeftRightEdge = undoBtn.getX() - 12;

    if (appMode == AppMode::Drums)
    {
        const auto badgeFont = makeFont (10.5f, true);
        const juce::String drumLabel = "16-SLOT DRUM KIT";
        const int dw = measurePillWidth (drumLabel, badgeFont, 10);
        if (leftX + dw <= maxLeftRightEdge)
            drawPill (g, leftX, centerY, pillHeight, drumLabel, kPillBg, kBorder, kTextMuted, badgeFont, 10);
        return;
    }

    const bool hasSample = fileName.isNotEmpty();
    const juce::String fileDisplay = hasSample ? fileName : "No sample loaded";
    const auto fileFont = makeFont (11.5f, hasSample);
    const int desiredFileW = measurePillWidth (fileDisplay, fileFont, 12, 140);
    const int fileW = juce::jmin (desiredFileW, juce::jmax (80, maxLeftRightEdge - leftX));

    if (fileW > 0)
    {
        const auto fileRect = juce::Rectangle<float> (static_cast<float> (leftX),
                                                      static_cast<float> (centerY - pillHeight / 2),
                                                      static_cast<float> (fileW),
                                                      static_cast<float> (pillHeight));
        g.setColour (kPillBg);
        g.fillRoundedRectangle (fileRect, 5.0f);
        g.setColour (kBorder);
        g.drawRoundedRectangle (fileRect.reduced (0.5f), 5.0f, 1.0f);
        g.setColour (hasSample ? kTextPrimary : kTextDim);
        g.setFont (fileFont);
        g.drawText (fileDisplay,
                    fileRect.reduced (10.0f, 0.0f).toNearestInt(),
                    juce::Justification::centredLeft,
                    true);
        leftX += fileW + gap;
    }

    if (hasSample)
    {
        const auto badgeFont = makeFont (10.5f, true);
        const juce::String keyText = getKeyBadgeText();
        const int keyW = measurePillWidth (keyText, badgeFont, 10);
        if (leftX + keyW <= maxLeftRightEdge)
        {
            const bool isReady = (keyStatus == KeyStatus::Ready && keyLabel.isNotEmpty());
            const juce::Colour keyBg = isReady ? kAccentSoft : kAltPillBg;
            const juce::Colour keyBorder = isReady ? kAccent : kBorder;
            const juce::Colour keyTextCol = isReady ? kAccent
                                                    : (keyStatus == KeyStatus::Analyzing ? kTextMuted : kTextDim);
            leftX += drawPill (g, leftX, centerY, pillHeight, keyText, keyBg, keyBorder, keyTextCol, badgeFont, 10) + gap;
        }

        const juce::String tempoText = juce::String::fromUTF8 ("ORIG TEMPO \xc2\xb7 NO SYNC");
        const int tempoW = measurePillWidth (tempoText, badgeFont, 10);
        if (leftX + tempoW <= maxLeftRightEdge)
        {
            drawPill (g, leftX, centerY, pillHeight, tempoText, kAltPillBg, kBorder, kTextMuted, badgeFont, 10);
        }
    }
}
