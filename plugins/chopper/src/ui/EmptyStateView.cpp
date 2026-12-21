#include "EmptyStateView.h"

namespace
{
    constexpr juce::uint32 kDropZoneBg       = 0xff121419;
    constexpr juce::uint32 kDropZoneBorder   = 0xff4a5163;
    constexpr juce::uint32 kAccentCyan       = 0xff5ec2e6;
    constexpr juce::uint32 kAccentTint       = 0xff223a47;
    constexpr juce::uint32 kIconBoxBg        = 0xff242832;
    constexpr juce::uint32 kTextPrimary      = 0xfff2f4f8;
    constexpr juce::uint32 kTextMuted        = 0xff9aa3b5;
    constexpr juce::uint32 kTextDim          = 0xff6b7385;
    constexpr juce::uint32 kTextError        = 0xfff06a6a;

    constexpr float kCornerRadius            = 12.0f;
    constexpr float kIconBoxSize             = 56.0f;
    constexpr float kIconBoxRadius           = 10.0f;
    constexpr int   kButtonWidth             = 196;
    constexpr int   kButtonHeight            = 38;
}

EmptyStateView::EmptyStateView()
{
    browseButton.setButtonText ("Browse Audio File...");
    browseButton.setColour (juce::TextButton::buttonColourId, juce::Colour (kAccentTint));
    browseButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (kAccentTint).brighter (0.12f));
    browseButton.setColour (juce::TextButton::textColourOffId, juce::Colour (kAccentCyan));
    browseButton.setColour (juce::TextButton::textColourOnId, juce::Colour (kAccentCyan));
    browseButton.setColour (juce::ComboBox::outlineColourId, juce::Colour (kAccentCyan));
    browseButton.onClick = [this]() { openFileChooser(); };
    addAndMakeVisible (browseButton);
}

void EmptyStateView::setDragOver (bool isOver)
{
    if (dragOver == isOver)
        return;

    dragOver = isOver;
    repaint();
}

void EmptyStateView::setErrorMessage (const juce::String& message)
{
    if (errorMessage == message)
        return;

    errorMessage = message;
    repaint();
}

void EmptyStateView::openFileChooser()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Select an audio sample",
        juce::File(),
        "*.wav;*.flac;*.mp3;*.aiff;*.aif");

    const auto flags = juce::FileBrowserComponent::openMode
                     | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync (flags, [this] (const juce::FileChooser& chooser)
    {
        const auto selectedFile = chooser.getResult();
        fileChooser.reset();

        if (selectedFile.existsAsFile() && onFileSelected)
            onFileSelected (selectedFile);
    });
}

void EmptyStateView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto zoneBounds = bounds.reduced (16.0f);

    // Drop zone background
    g.setColour (juce::Colour (kDropZoneBg));
    g.fillRoundedRectangle (zoneBounds, kCornerRadius);

    // Subtle drag-over tint
    if (dragOver)
    {
        g.setColour (juce::Colour (kAccentTint).withAlpha (0.35f));
        g.fillRoundedRectangle (zoneBounds, kCornerRadius);
    }

    // Drop zone border
    g.setColour (juce::Colour (dragOver ? kAccentCyan : kDropZoneBorder));
    g.drawRoundedRectangle (zoneBounds.reduced (0.5f), kCornerRadius, dragOver ? 2.0f : 1.0f);

    // Centered vertical stack
    const float centerX = zoneBounds.getCentreX();
    const float centerY = zoneBounds.getCentreY();

    const float iconY = centerY - 98.0f;
    const juce::Rectangle<float> iconBox (centerX - kIconBoxSize * 0.5f, iconY, kIconBoxSize, kIconBoxSize);

    g.setColour (juce::Colour (kIconBoxBg));
    g.fillRoundedRectangle (iconBox, kIconBoxRadius);
    g.setColour (juce::Colour (dragOver ? kAccentCyan : kDropZoneBorder));
    g.drawRoundedRectangle (iconBox.reduced (0.5f), kIconBoxRadius, 1.0f);

    g.setColour (juce::Colour (kAccentCyan));
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText ("WAV", iconBox, juce::Justification::centred, false);

    // Title
    const juce::Rectangle<float> titleArea (zoneBounds.getX() + 24.0f, iconBox.getBottom() + 18.0f,
                                            zoneBounds.getWidth() - 48.0f, 28.0f);
    g.setColour (juce::Colour (kTextPrimary));
    g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
    g.drawText ("Drop an audio sample here to start", titleArea, juce::Justification::centred, true);

    // Subtitle
    const juce::Rectangle<float> subtitleArea (zoneBounds.getX() + 36.0f, titleArea.getBottom() + 6.0f,
                                               zoneBounds.getWidth() - 72.0f, 34.0f);
    g.setColour (juce::Colour (kTextMuted));
    g.setFont (juce::Font (juce::FontOptions (13.0f)));
    g.drawFittedText (juce::String::fromUTF8 ("WAV \xc2\xb7 FLAC \xc2\xb7 MP3 \xc2\xb7 AIFF  \xe2\x80\x94  Keeps original tempo (no auto-sync on load). Key detection runs quietly in the background."),
                      subtitleArea.toNearestInt(),
                      juce::Justification::centred,
                      2);

    // Error line below the button (when non-empty)
    if (errorMessage.isNotEmpty())
    {
        const auto errorArea = juce::Rectangle<int> (static_cast<int> (zoneBounds.getX()) + 24,
                                                     browseButton.getBottom() + 12,
                                                     static_cast<int> (zoneBounds.getWidth()) - 48,
                                                     22);
        g.setColour (juce::Colour (kTextError));
        g.setFont (juce::Font (juce::FontOptions (12.5f)));
        g.drawText (errorMessage, errorArea, juce::Justification::centred, true);
    }

    // Bottom-left subtle caption
    const auto captionArea = juce::Rectangle<int> (static_cast<int> (zoneBounds.getX()) + 16,
                                                   static_cast<int> (zoneBounds.getBottom()) - 28,
                                                   static_cast<int> (zoneBounds.getWidth()) - 32,
                                                   18);
    g.setColour (juce::Colour (kTextDim));
    g.setFont (juce::Font (juce::FontOptions (11.5f)));
    g.drawText ("Adaptive input: switch between MIDI Piano (25 / 49 / 61 / 88 keys) and QWERTY view in the top bar",
                captionArea, juce::Justification::centredLeft, true);
}

void EmptyStateView::resized()
{
    const auto zoneBounds = getLocalBounds().reduced (16);
    const int centerX = zoneBounds.getCentreX();
    const int centerY = zoneBounds.getCentreY();

    browseButton.setBounds (centerX - kButtonWidth / 2,
                            centerY + 42,
                            kButtonWidth,
                            kButtonHeight);
}
