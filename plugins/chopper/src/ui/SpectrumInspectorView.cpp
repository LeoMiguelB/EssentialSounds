#include "ui/SpectrumInspectorView.h"

#include <array>
#include <cmath>

namespace
{
constexpr int kHeaderHeight = 36;
constexpr int kAxisWidth    = 62;

const juce::Colour kDrawerBg   { 0xff101216 };
const juce::Colour kBarBg      { 0xff1e2128 };
const juce::Colour kAxisBg     { 0xff161920 };
const juce::Colour kBorder     { 0xff323744 };
const juce::Colour kAccent     { 0xff5ec2e6 };
const juce::Colour kAccentSoft { 0xff223a47 };
const juce::Colour kGuideMint  { 0xff6ee7b7 };
const juce::Colour kTextMuted  { 0xff9aa3b5 };
const juce::Colour kTextDim    { 0xff6b7385 };
const juce::Colour kPillDark   { 0xff0d1318 };

void styleToggleButton (juce::TextButton& btn, bool active)
{
    btn.setColour (juce::TextButton::buttonColourId, active ? kAccentSoft : juce::Colour { 0xff16181d });
    btn.setColour (juce::TextButton::buttonOnColourId, kAccentSoft);
    btn.setColour (juce::TextButton::textColourOffId, active ? kAccent : kTextMuted);
    btn.setColour (juce::TextButton::textColourOnId, kAccent);
}
} // namespace

SpectrumInspectorView::SpectrumInspectorView()
{
    auto setupPreset = [this] (juce::TextButton& btn, SpectrumRangePreset p)
    {
        btn.onClick = [this, p]() { setRangePreset (p); };
        addAndMakeVisible (btn);
    };

    setupPreset (bassBtn, SpectrumRangePreset::Bass);
    setupPreset (midBtn,  SpectrumRangePreset::Mid);
    setupPreset (topBtn,  SpectrumRangePreset::Top);
    setupPreset (fullBtn, SpectrumRangePreset::Full);

    noteGuideBtn.onClick = [this]() { setNoteGuideEnabled (! noteGuideEnabled); };
    addAndMakeVisible (noteGuideBtn);

    refSineBtn.onClick = [this]() { setRefSineEnabled (! refSineEnabled); };
    addAndMakeVisible (refSineBtn);

    bassBtn.setTooltip ("Focus spectrogram on bass & sub frequencies (20–250 Hz).");
    midBtn.setTooltip ("Focus spectrogram on chords, keys, guitars, and vocals (150–1,200 Hz).");
    topBtn.setTooltip ("Focus spectrogram on lead melodies & upper harmonics (800–6,000 Hz).");
    fullBtn.setTooltip ("Show the full audible spectrum overview (20 Hz–12 kHz).");
    noteGuideBtn.setTooltip ("Toggle the recall-biased Note Guide overlay on top of the raw heatmap.");
    refSineBtn.setTooltip ("Ref Sine: when ON, click and hold any bright band on the heatmap to hear a quiet reference sine tone.");

    setRangePreset (SpectrumRangePreset::Bass);
    setNoteGuideEnabled (true);
    setRefSineEnabled (true);
}

void SpectrumInspectorView::setSpectrumCache (std::shared_ptr<const SpectrumCache> newCache)
{
    cache = std::move (newCache);
    rebuildHeatmapImage();
    repaint();
}

void SpectrumInspectorView::setRangePreset (SpectrumRangePreset preset)
{
    rangePreset = preset;
    styleToggleButton (bassBtn, preset == SpectrumRangePreset::Bass);
    styleToggleButton (midBtn,  preset == SpectrumRangePreset::Mid);
    styleToggleButton (topBtn,  preset == SpectrumRangePreset::Top);
    styleToggleButton (fullBtn, preset == SpectrumRangePreset::Full);

    rebuildHeatmapImage();
    repaint();
}

void SpectrumInspectorView::setNoteGuideEnabled (bool enabled)
{
    noteGuideEnabled = enabled;
    noteGuideBtn.setButtonText (enabled ? "Note Guide: ON (Recall)" : "Note Guide: OFF");
    styleToggleButton (noteGuideBtn, enabled);
    repaint();
}

void SpectrumInspectorView::setRefSineEnabled (bool enabled)
{
    refSineEnabled = enabled;
    refSineBtn.setButtonText (enabled ? "Ref Sine: ON" : "Ref Sine: OFF");
    styleToggleButton (refSineBtn, enabled);

    if (! enabled && sineAuditioning)
    {
        sineAuditioning = false;
        if (onReferenceSineChanged)
            onReferenceSineChanged (hoverReadout.freqHz, false);
    }
    repaint();
}

void SpectrumInspectorView::setPlayheadFraction (float fraction)
{
    const float clamped = juce::jlimit (0.0f, 1.0f, fraction);
    if (std::abs (playheadFraction - clamped) < 0.0005f)
        return;

    playheadFraction = clamped;
    repaint();
}

juce::Rectangle<int> SpectrumInspectorView::getHeatmapArea() const
{
    auto b = getLocalBounds();
    b.removeFromTop (kHeaderHeight);
    b.removeFromLeft (kAxisWidth);
    return b.reduced (0, 2);
}

float SpectrumInspectorView::yToFreqHz (float y) const noexcept
{
    const auto area = getHeatmapArea().toFloat();
    if (area.getHeight() <= 1.0f)
        return 44.0f;

    const float fracFromBottom = 1.0f - juce::jlimit (0.0f, 1.0f, (y - area.getY()) / area.getHeight());
    const auto bounds = SpectrumCache::getPresetBounds (rangePreset);
    return bounds.minHz * std::pow (bounds.maxHz / bounds.minHz, fracFromBottom);
}

float SpectrumInspectorView::freqHzToY (float freqHz) const noexcept
{
    const auto area = getHeatmapArea().toFloat();
    const auto bounds = SpectrumCache::getPresetBounds (rangePreset);
    const float f = juce::jlimit (bounds.minHz, bounds.maxHz, freqHz);
    const float fracFromBottom = std::log (f / bounds.minHz) / std::log (bounds.maxHz / bounds.minHz);
    return area.getBottom() - fracFromBottom * area.getHeight();
}

juce::Colour SpectrumInspectorView::heatColour (float t) noexcept
{
    // FL Studio Wave Candy-inspired thermal ramp:
    // dark purple/blue -> crimson/red -> bright orange -> yellow/white
    struct Stop { float pos; uint8_t r, g, b; };
    constexpr std::array<Stop, 5> stops {{
        { 0.00f,  18,  15,  31 }, // #120F1F
        { 0.30f,  59,  42, 117 }, // #3B2A75
        { 0.56f, 201,  47,  43 }, // #C92F2B
        { 0.80f, 255, 125,  46 }, // #FF7D2E
        { 1.00f, 255, 242, 168 }, // #FFF2A8
    }};

    const float v = juce::jlimit (0.0f, 1.0f, t);
    for (size_t i = 1; i < stops.size(); ++i)
    {
        if (v <= stops[i].pos)
        {
            const float local = (v - stops[i - 1].pos) / (stops[i].pos - stops[i - 1].pos);
            const auto lerp = [local] (uint8_t a, uint8_t b) -> uint8_t
            {
                return static_cast<uint8_t> (std::lround (a + (b - a) * local));
            };
            return juce::Colour::fromRGB (lerp (stops[i - 1].r, stops[i].r),
                                          lerp (stops[i - 1].g, stops[i].g),
                                          lerp (stops[i - 1].b, stops[i].b));
        }
    }
    return juce::Colour::fromRGB (255, 242, 168);
}

void SpectrumInspectorView::rebuildHeatmapImage()
{
    if (cache == nullptr || cache->numColumns <= 0)
    {
        heatmapImage = {};
        return;
    }

    const auto bounds = SpectrumCache::getPresetBounds (rangePreset);
    const float minRowF = SpectrumCache::freqHzToRow (bounds.minHz) * static_cast<float> (SpectrumCache::kLogRows - 1);
    const float maxRowF = SpectrumCache::freqHzToRow (bounds.maxHz) * static_cast<float> (SpectrumCache::kLogRows - 1);
    const int rowMin = juce::jlimit (0, SpectrumCache::kLogRows - 1, static_cast<int> (std::floor (minRowF)));
    const int rowMax = juce::jlimit (rowMin + 1, SpectrumCache::kLogRows - 1, static_cast<int> (std::ceil (maxRowF)));
    const int sliceH = rowMax - rowMin + 1;
    const int cols = cache->numColumns;

    juce::Image img (juce::Image::ARGB, cols, sliceH, false);
    juce::Image::BitmapData bm (img, juce::Image::BitmapData::writeOnly);

    for (int y = 0; y < sliceH; ++y)
    {
        const int row = rowMax - y; // high frequencies at top
        const size_t rowOffset = static_cast<size_t> (row) * static_cast<size_t> (cols);
        for (int x = 0; x < cols; ++x)
        {
            const float mag = cache->magnitudes[rowOffset + static_cast<size_t> (x)];
            bm.setPixelColour (x, y, heatColour (mag));
        }
    }

    heatmapImage = std::move (img);
}

void SpectrumInspectorView::resized()
{
    int x = 312;
    const int y = 6;
    const int h = 24;
    const int pw = 48;

    bassBtn.setBounds (x, y, pw, h); x += pw;
    midBtn.setBounds  (x, y, pw, h); x += pw;
    topBtn.setBounds  (x, y, pw, h); x += pw;
    fullBtn.setBounds (x, y, pw, h); x += pw + 10;

    noteGuideBtn.setBounds (x, y, 168, h); x += 176;
    refSineBtn.setBounds   (x, y, 112, h);
}

void SpectrumInspectorView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds();
    g.fillAll (kDrawerBg);

    // Header bar
    auto header = bounds.withHeight (kHeaderHeight);
    g.setColour (kBarBg);
    g.fillRect (header);
    g.setColour (kBorder);
    g.fillRect (0, kHeaderHeight - 1, bounds.getWidth(), 1);

    g.setColour (kAccent);
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    g.drawText ("SPECTRUM INSPECTOR  (STATIC HIGH-RES FFT)", 14, 0, 290, kHeaderHeight, juce::Justification::centredLeft, false);

    // Live hover readout pill on right
    const auto readoutRect = juce::Rectangle<float> (static_cast<float> (bounds.getRight() - 246), 6.0f, 234.0f, 24.0f);
    g.setColour (kPillDark);
    g.fillRoundedRectangle (readoutRect, 4.0f);
    g.setColour (hasHover ? kGuideMint : kBorder);
    g.drawRoundedRectangle (readoutRect.reduced (0.5f), 4.0f, 1.0f);

    const auto readoutText = hasHover
        ? ("HOVER:  " + hoverReadout.noteName
           + juce::String::fromUTF8 ("  \xc2\xb7  ")
           + juce::String (hoverReadout.freqHz, 1) + " Hz"
           + juce::String::fromUTF8 ("  \xc2\xb7  ")
           + (hoverReadout.centsOffset >= 0 ? "+" : "")
           + juce::String (hoverReadout.centsOffset)
           + juce::String::fromUTF8 ("\xc2\xa2"))
        : juce::String ("HOVER:  --");

    g.setColour (hasHover ? kGuideMint : kTextDim);
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    g.drawText (readoutText, readoutRect.toNearestInt(), juce::Justification::centred, false);

    // Y-axis sidebar
    auto axisArea = bounds.withTrimmedTop (kHeaderHeight).withWidth (kAxisWidth);
    g.setColour (kAxisBg);
    g.fillRect (axisArea);
    g.setColour (kBorder);
    g.fillRect (axisArea.getRight() - 1, axisArea.getY(), 1, axisArea.getHeight());

    const auto specArea = getHeatmapArea();
    const auto rangeBounds = SpectrumCache::getPresetBounds (rangePreset);

    // Draw pixel-raster Wave Candy-style heatmap
    if (heatmapImage.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
        g.drawImage (heatmapImage, specArea.toFloat());
    }
    else
    {
        g.setColour (kTextDim);
        g.setFont (juce::Font (juce::FontOptions (12.0f)));
        g.drawText ("Analyzing spectrum...", specArea, juce::Justification::centred, false);
    }

    // Subtle log-frequency horizontal grid lines + labels
    const int numTicks = 6;
    g.setFont (juce::Font (juce::FontOptions (9.0f)));
    for (int i = 0; i < numTicks; ++i)
    {
        const float frac = static_cast<float> (i + 1) / static_cast<float> (numTicks + 1);
        const float f = rangeBounds.minHz * std::pow (rangeBounds.maxHz / rangeBounds.minHz, frac);
        const float y = freqHzToY (f);
        const auto p = SpectrumCache::freqHzToPitchReadout (f);

        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.fillRect (static_cast<float> (specArea.getX()), y, static_cast<float> (specArea.getWidth()), 1.0f);

        g.setColour (kTextDim);
        g.drawText (juce::String (static_cast<int> (std::lround (f))) + " " + p.noteName,
                    4, static_cast<int> (y) - 7, kAxisWidth - 10, 14, juce::Justification::centredRight, false);
    }

    // Recall-biased Note Guide overlay (drawn lightly over heatmap so raw bands always show through)
    if (noteGuideEnabled && cache != nullptr && cache->numColumns > 0)
    {
        g.setColour (kGuideMint.withAlpha (0.72f));
        const float colW = static_cast<float> (specArea.getWidth()) / static_cast<float> (cache->numColumns);

        for (const auto& pt : cache->noteGuide)
        {
            if (pt.freqHz < rangeBounds.minHz || pt.freqHz > rangeBounds.maxHz)
                continue;

            const float px = static_cast<float> (specArea.getX()) + static_cast<float> (pt.column) * colW;
            const float py = freqHzToY (pt.freqHz);
            g.fillRect (px, py - 1.0f, juce::jmax (1.5f, colW), 2.0f);
        }
    }

    // Synced vertical playhead
    const float phX = static_cast<float> (specArea.getX()) + playheadFraction * static_cast<float> (specArea.getWidth());
    g.setColour (kAccent);
    g.fillRect (phX, static_cast<float> (specArea.getY()), 1.5f, static_cast<float> (specArea.getHeight()));

    // Hover crosshair
    if (hasHover && specArea.contains (hoverPos))
    {
        g.setColour (kGuideMint.withAlpha (0.55f));
        g.fillRect (static_cast<float> (hoverPos.x), static_cast<float> (specArea.getY()), 1.0f, static_cast<float> (specArea.getHeight()));
        g.fillRect (static_cast<float> (specArea.getX()), static_cast<float> (hoverPos.y), static_cast<float> (specArea.getWidth()), 1.0f);
        g.setColour (kGuideMint);
        g.fillEllipse (static_cast<float> (hoverPos.x - 4), static_cast<float> (hoverPos.y - 4), 8.0f, 8.0f);
    }

    // Outer accent border
    g.setColour (kAccent);
    g.drawRoundedRectangle (bounds.toFloat().reduced (0.5f), 6.0f, 1.0f);
}

void SpectrumInspectorView::updateHoverFromPoint (juce::Point<int> pt)
{
    const auto specArea = getHeatmapArea();
    if (! specArea.contains (pt))
    {
        hasHover = false;
        repaint();
        return;
    }

    hasHover = true;
    hoverPos = pt;
    hoverReadout = SpectrumCache::freqHzToPitchReadout (yToFreqHz (static_cast<float> (pt.y)));
    repaint();
}

void SpectrumInspectorView::mouseMove (const juce::MouseEvent& e)
{
    updateHoverFromPoint (e.getPosition());
}

void SpectrumInspectorView::mouseExit (const juce::MouseEvent&)
{
    hasHover = false;
    if (sineAuditioning)
    {
        sineAuditioning = false;
        if (onReferenceSineChanged)
            onReferenceSineChanged (hoverReadout.freqHz, false);
    }
    repaint();
}

void SpectrumInspectorView::mouseDown (const juce::MouseEvent& e)
{
    updateHoverFromPoint (e.getPosition());
    if (refSineEnabled && hasHover)
    {
        sineAuditioning = true;
        if (onReferenceSineChanged)
            onReferenceSineChanged (hoverReadout.freqHz, true);
    }
}

void SpectrumInspectorView::mouseDrag (const juce::MouseEvent& e)
{
    updateHoverFromPoint (e.getPosition());
    if (sineAuditioning && onReferenceSineChanged)
        onReferenceSineChanged (hoverReadout.freqHz, hasHover);
}

void SpectrumInspectorView::mouseUp (const juce::MouseEvent&)
{
    if (sineAuditioning)
    {
        sineAuditioning = false;
        if (onReferenceSineChanged)
            onReferenceSineChanged (hoverReadout.freqHz, false);
    }
}
