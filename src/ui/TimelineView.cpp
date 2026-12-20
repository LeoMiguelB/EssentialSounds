#include "ui/TimelineView.h"

#include <array>
#include <cmath>

namespace
{
constexpr int kRulerHeight = 24;
constexpr float kEdgeHitPx = 7.0f;

const juce::Colour kBg          { 0xff121419 };
const juce::Colour kRulerBg     { 0xff1e2128 };
const juce::Colour kBorder      { 0xff323744 };
const juce::Colour kGridBar     { 0xff323846 };
const juce::Colour kGridBeat    { 0xff232833 };
const juce::Colour kWaveDim     { 0xff656d80 };
const juce::Colour kWaveSel     { 0xffd8dee9 };
const juce::Colour kAccent      { 0xff5ec2e6 };
const juce::Colour kActiveGreen { 0xff44c78a };
const juce::Colour kArmRed      { 0xfff06a6a };
const juce::Colour kTextPrimary { 0xfff2f4f8 };
const juce::Colour kTextMuted   { 0xff9aa3b5 };
const juce::Colour kTextDim     { 0xff6b7385 };
const juce::Colour kTagBg       { 0xff242832 };

constexpr std::array<const char*, 12> kNotes {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};
} // namespace

juce::String TimelineView::midiNoteName (int midiNote)
{
    const int n = juce::jlimit (0, 127, midiNote);
    return juce::String (kNotes[static_cast<size_t> (n % 12)]) + juce::String ((n / 12) - 1);
}

void TimelineView::setSample (std::shared_ptr<const SampleAsset> newSample)
{
    if (sample == newSample)
        return;

    sample = std::move (newSample);
    zoomFactor = 1.0;
    scrollFraction = 0.0;
    rebuildPeakCache();
    repaint();
}

void TimelineView::setChops (const std::vector<Chop>& newChops, uint32_t newSelectedId)
{
    chops = newChops;
    selectedChopId = newSelectedId;
    repaint();
}

void TimelineView::setWarpMarkers (const std::vector<WarpMarker>& markers)
{
    warpMarkers = markers;
    repaint();
}

void TimelineView::setWarpLocked (bool locked)
{
    warpLocked = locked;
    repaint();
}

void TimelineView::setPlayheadSample (int samplePos)
{
    if (playheadSample == samplePos)
        return;

    playheadSample = samplePos;
    repaint();
}

void TimelineView::setActiveChop (uint32_t chopId, int activeSamplePos)
{
    if (activeChopId == chopId && activeChopSample == activeSamplePos)
        return;

    activeChopId = chopId;
    activeChopSample = activeSamplePos;
    repaint();
}

void TimelineView::setArmed (bool isArmed)
{
    if (armed == isArmed)
        return;

    armed = isArmed;
    repaint();
}

void TimelineView::zoomIn()
{
    zoomFactor = juce::jlimit (1.0, 32.0, zoomFactor * 1.35);
    repaint();
}

void TimelineView::zoomOut()
{
    zoomFactor = juce::jlimit (1.0, 32.0, zoomFactor / 1.35);
    repaint();
}

void TimelineView::resetZoom()
{
    zoomFactor = 1.0;
    scrollFraction = 0.0;
    repaint();
}

void TimelineView::rebuildPeakCache()
{
    peakCache.clear();
    if (sample == nullptr || sample->numSamples() <= 0 || sample->numChannels() <= 0)
        return;

    const int total = sample->numSamples();
    const int chCount = sample->numChannels();
    peakCache.resize (kPeakBuckets);

    for (int b = 0; b < kPeakBuckets; ++b)
    {
        const int s0 = static_cast<int> ((static_cast<int64_t> (b) * total) / kPeakBuckets);
        const int s1 = juce::jmax (s0 + 1, static_cast<int> ((static_cast<int64_t> (b + 1) * total) / kPeakBuckets));
        float minV = 0.0f;
        float maxV = 0.0f;

        for (int s = s0; s < s1; ++s)
        {
            float v = 0.0f;
            for (int ch = 0; ch < chCount; ++ch)
                v += sample->buffer.getSample (ch, s);
            v /= static_cast<float> (chCount);
            minV = juce::jmin (minV, v);
            maxV = juce::jmax (maxV, v);
        }

        peakCache[static_cast<size_t> (b)] = { minV, maxV };
    }
}

juce::Rectangle<int> TimelineView::getRulerArea() const
{
    return getLocalBounds().withHeight (kRulerHeight);
}

juce::Rectangle<int> TimelineView::getWaveArea() const
{
    return getLocalBounds().withTrimmedTop (kRulerHeight);
}

int TimelineView::getVisibleSampleCount() const noexcept
{
    if (sample == nullptr || sample->numSamples() <= 0)
        return 1;

    return juce::jmax (64, static_cast<int> (static_cast<double> (sample->numSamples()) / zoomFactor));
}

int TimelineView::getVisibleSampleStart() const noexcept
{
    if (sample == nullptr || sample->numSamples() <= 0)
        return 0;

    const int vis = getVisibleSampleCount();
    const int maxStart = juce::jmax (0, sample->numSamples() - vis);
    return static_cast<int> (std::llround (scrollFraction * static_cast<double> (maxStart)));
}

float TimelineView::sampleToX (int samplePos) const noexcept
{
    const auto w = getWaveArea().toFloat();
    const int visStart = getVisibleSampleStart();
    const int visCount = getVisibleSampleCount();
    return w.getX() + (static_cast<float> (samplePos - visStart) / static_cast<float> (visCount)) * w.getWidth();
}

int TimelineView::xToSample (float x) const noexcept
{
    if (sample == nullptr || sample->numSamples() <= 0)
        return 0;

    const auto w = getWaveArea().toFloat();
    const float frac = juce::jlimit (0.0f, 1.0f, (x - w.getX()) / juce::jmax (1.0f, w.getWidth()));
    const int pos = getVisibleSampleStart() + static_cast<int> (std::llround (frac * static_cast<float> (getVisibleSampleCount())));
    return juce::jlimit (0, sample->numSamples(), pos);
}

void TimelineView::resized()
{
}

void TimelineView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds();
    const auto ruler = getRulerArea();
    const auto wave = getWaveArea();

    g.setColour (kBg);
    g.fillRoundedRectangle (bounds.toFloat(), 6.0f);

    // Top ruler with inline Beat / Warp Grid markers
    g.setColour (kRulerBg);
    g.fillRect (ruler);
    g.setColour (kBorder);
    g.fillRect (0, ruler.getBottom() - 1, bounds.getWidth(), 1);

    if (sample != nullptr && sample->numSamples() > 0)
    {
        // Render inline warp markers (or default 12 beat ticks if none set yet)
        if (! warpMarkers.empty())
        {
            g.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
            for (const auto& wm : warpMarkers)
            {
                const float wx = sampleToX (static_cast<int> (std::llround (wm.samplePos)));
                if (wx < -20.0f || wx > static_cast<float> (bounds.getWidth()) + 20.0f)
                    continue;

                const bool isBar = (std::abs (std::fmod (wm.beatPos, 4.0)) < 0.01);
                g.setColour (isBar ? kGridBar : kGridBeat);
                g.fillRect (wx, static_cast<float> (wave.getY()), 1.0f, static_cast<float> (wave.getHeight()));

                g.setColour (warpLocked ? kTextDim : (isBar ? kTextMuted : kTextDim));
                g.fillRoundedRectangle (wx, static_cast<float> (ruler.getY() + 13), 6.0f, 10.0f, 1.0f);

                const int barNum = static_cast<int> (std::floor (wm.beatPos / 4.0)) + 1;
                const int beatNum = (static_cast<int> (std::llround (wm.beatPos)) % 4) + 1;
                g.setColour (isBar ? kTextPrimary : kTextDim);
                g.drawText (juce::String (barNum) + "." + juce::String (beatNum),
                            static_cast<int> (wx) + 8, ruler.getY() + 4, 34, 16, juce::Justification::centredLeft, false);
            }
        }

        // Selected & real-time active chop translucent highlights
        for (const auto& ch : chops)
        {
            const bool isSel = (ch.id == selectedChopId);
            const bool isActive = (activeChopId != 0 && ch.id == activeChopId);
            if (! isSel && ! isActive)
                continue;

            const float x0 = sampleToX (ch.startSample);
            const float x1 = sampleToX (ch.endSample);
            if (isActive)
            {
                g.setColour (kActiveGreen.withAlpha (0.26f));
                g.fillRect (x0, static_cast<float> (wave.getY()), juce::jmax (2.0f, x1 - x0), static_cast<float> (wave.getHeight()));
            }
            else if (isSel)
            {
                g.setColour (kAccent.withAlpha (0.14f));
                g.fillRect (x0, static_cast<float> (wave.getY()), juce::jmax (1.0f, x1 - x0), static_cast<float> (wave.getHeight()));
            }
        }

        // Zero crossing line
        const float midY = static_cast<float> (wave.getCentreY());
        g.setColour (juce::Colour { 0xff2d323e });
        g.fillRect (0.0f, midY, static_cast<float> (wave.getWidth()), 1.0f);

        // Monochrome waveform peak envelope
        if (! peakCache.empty())
        {
            const float halfH = static_cast<float> (wave.getHeight()) * 0.44f;
            const int visStart = getVisibleSampleStart();
            const int visCount = getVisibleSampleCount();
            const int totalSamples = sample->numSamples();

            const int pxW = wave.getWidth();
            for (int px = 0; px < pxW; ++px)
            {
                const int s = visStart + static_cast<int> ((static_cast<int64_t> (px) * visCount) / juce::jmax (1, pxW));
                const int bucket = juce::jlimit (0, kPeakBuckets - 1, static_cast<int> ((static_cast<int64_t> (s) * kPeakBuckets) / totalSamples));
                const auto& pk = peakCache[static_cast<size_t> (bucket)];

                bool inSelected = false;
                for (const auto& ch : chops)
                {
                    if (ch.id == selectedChopId && s >= ch.startSample && s <= ch.endSample)
                    {
                        inSelected = true;
                        break;
                    }
                }

                const float yTop = midY - pk.maxV * halfH;
                const float yBot = midY - pk.minV * halfH;
                g.setColour (inSelected ? kWaveSel : kWaveDim);
                g.fillRect (static_cast<float> (wave.getX() + px), yTop, 1.0f, juce::jmax (1.0f, yBot - yTop));
            }
        }

        // Chop markers & note tags
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        for (const auto& ch : chops)
        {
            const bool isSel = (ch.id == selectedChopId);
            const bool isActive = (activeChopId != 0 && ch.id == activeChopId);
            const float x0 = sampleToX (ch.startSample);
            const float x1 = sampleToX (ch.endSample);

            const juce::Colour lineCol = isActive ? kActiveGreen : (isSel ? kAccent : kTextMuted);
            g.setColour (lineCol);
            g.fillRect (x0, static_cast<float> (wave.getY()), (isSel || isActive) ? 2.5f : 1.0f, static_cast<float> (wave.getHeight()));
            if (isSel || isActive)
                g.fillRect (x1, static_cast<float> (wave.getY()), isActive ? 2.0f : 1.5f, static_cast<float> (wave.getHeight()));

            const auto tagRect = juce::Rectangle<float> (x0 + 2.0f, static_cast<float> (wave.getY() + 3), 32.0f, 16.0f);
            g.setColour (isActive ? kActiveGreen : (isSel ? kAccent : kTagBg));
            g.fillRoundedRectangle (tagRect, 3.0f);
            g.setColour ((isSel || isActive) ? juce::Colour { 0xff0d1318 } : kTextPrimary);
            g.drawText (midiNoteName (ch.assignedNote), tagRect.toNearestInt(), juce::Justification::centred, false);
        }

        // Live active chop playhead (shows exact position, including Play Through past the chop end!)
        if (activeChopId != 0 && activeChopSample >= 0)
        {
            const float ax = sampleToX (activeChopSample);
            g.setColour (kActiveGreen);
            g.fillRect (ax, static_cast<float> (wave.getY()), 2.0f, static_cast<float> (wave.getHeight()));
        }

        // Playhead
        const float phX = sampleToX (playheadSample);
        const juce::Colour phCol = armed ? kArmRed : kAccent;
        g.setColour (phCol);
        g.fillRect (phX, static_cast<float> (ruler.getBottom() - 6), 2.0f, static_cast<float> (wave.getHeight() + 6));
        g.fillRoundedRectangle (phX - 4.0f, static_cast<float> (ruler.getBottom() - 10), 10.0f, 8.0f, 2.0f);
    }

    // Subtle legend in bottom-right
    const auto legend = juce::Rectangle<float> (static_cast<float> (bounds.getRight() - 266),
                                                static_cast<float> (bounds.getBottom() - 22),
                                                258.0f, 18.0f);
    g.setColour (juce::Colour { 0xe616181d });
    g.fillRoundedRectangle (legend, 3.0f);
    g.setColour (kBorder);
    g.drawRoundedRectangle (legend.reduced (0.5f), 3.0f, 1.0f);
    g.setColour (kTextDim);
    g.setFont (juce::Font (juce::FontOptions (8.5f)));
    g.drawText (juce::String::fromUTF8 ("Double-click: Slice \xc2\xb7 Drag edge: Trim \xc2\xb7 Top flags: Warp Grid"),
                legend.toNearestInt(), juce::Justification::centred, false);

    g.setColour (kBorder);
    g.drawRoundedRectangle (bounds.toFloat().reduced (0.5f), 6.0f, 1.0f);
}

void TimelineView::mouseDown (const juce::MouseEvent& e)
{
    if (sample == nullptr || sample->numSamples() <= 0)
        return;

    const auto pt = e.getPosition();

    // 1. Ruler warp marker drag (when unlocked)
    if (getRulerArea().contains (pt))
    {
        if (! warpLocked && ! warpMarkers.empty())
        {
            for (int i = 0; i < static_cast<int> (warpMarkers.size()); ++i)
            {
                const float wx = sampleToX (static_cast<int> (std::llround (warpMarkers[static_cast<size_t> (i)].samplePos)));
                if (std::abs (static_cast<float> (pt.x) - wx) <= 10.0f)
                {
                    dragKind = DragKind::WarpMarker;
                    dragWarpIndex = i;
                    return;
                }
            }
        }

        dragKind = DragKind::ScrubPlayhead;
        const int pos = xToSample (static_cast<float> (pt.x));
        playheadSample = pos;
        if (onPlayheadScrubbed)
            onPlayheadScrubbed (pos);
        repaint();
        return;
    }

    // 2. Chop edge trim hit test
    for (const auto& ch : chops)
    {
        const float x0 = sampleToX (ch.startSample);
        const float x1 = sampleToX (ch.endSample);
        if (std::abs (static_cast<float> (pt.x) - x0) <= kEdgeHitPx)
        {
            dragKind = DragKind::ChopStart;
            dragChopId = ch.id;
            dragStartSample = ch.startSample;
            dragEndSample = ch.endSample;
            selectedChopId = ch.id;
            if (onChopSelected) onChopSelected (ch.id);
            repaint();
            return;
        }
        if (ch.id == selectedChopId && std::abs (static_cast<float> (pt.x) - x1) <= kEdgeHitPx)
        {
            dragKind = DragKind::ChopEnd;
            dragChopId = ch.id;
            dragStartSample = ch.startSample;
            dragEndSample = ch.endSample;
            return;
        }
    }

    // 3. Select chop containing click
    const int clickedSample = xToSample (static_cast<float> (pt.x));
    for (const auto& ch : chops)
    {
        if (clickedSample >= ch.startSample && clickedSample <= ch.endSample)
        {
            selectedChopId = ch.id;
            if (onChopSelected) onChopSelected (ch.id);
            repaint();
            return;
        }
    }
}

void TimelineView::mouseDrag (const juce::MouseEvent& e)
{
    if (sample == nullptr || dragKind == DragKind::None)
        return;

    const int pos = xToSample (static_cast<float> (e.x));

    if (dragKind == DragKind::ScrubPlayhead)
    {
        playheadSample = pos;
        if (onPlayheadScrubbed)
            onPlayheadScrubbed (pos);
        repaint();
    }
    else if (dragKind == DragKind::WarpMarker && dragWarpIndex >= 0 && dragWarpIndex < static_cast<int> (warpMarkers.size()))
    {
        warpMarkers[static_cast<size_t> (dragWarpIndex)].samplePos = static_cast<double> (pos);
        repaint();
    }
    else if (dragKind == DragKind::ChopStart)
    {
        dragStartSample = juce::jlimit (0, juce::jmax (0, dragEndSample - 1), pos);
        for (auto& ch : chops)
            if (ch.id == dragChopId) { ch.startSample = dragStartSample; break; }
        repaint();
    }
    else if (dragKind == DragKind::ChopEnd)
    {
        dragEndSample = juce::jlimit (juce::jmin (sample->numSamples(), dragStartSample + 1), sample->numSamples(), pos);
        for (auto& ch : chops)
            if (ch.id == dragChopId) { ch.endSample = dragEndSample; break; }
        repaint();
    }
}

void TimelineView::mouseUp (const juce::MouseEvent&)
{
    if (dragKind == DragKind::ChopStart || dragKind == DragKind::ChopEnd)
    {
        if (onChopTrimmed)
            onChopTrimmed (dragChopId, dragStartSample, dragEndSample);
    }
    else if (dragKind == DragKind::WarpMarker)
    {
        if (onWarpMarkersChanged)
            onWarpMarkersChanged (warpMarkers);
    }

    dragKind = DragKind::None;
    dragWarpIndex = -1;
}

void TimelineView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (sample == nullptr || ! getWaveArea().contains (e.getPosition()))
        return;

    const int pos = xToSample (static_cast<float> (e.x));
    if (onAddChopAtSample)
        onAddChopAtSample (pos);
}

void TimelineView::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (sample == nullptr || sample->numSamples() <= 0)
        return;

    if (std::abs (wheel.deltaY) > 0.001f)
    {
        const double factor = (wheel.deltaY > 0.0f) ? 1.25 : 0.8;
        zoomFactor = juce::jlimit (1.0, 32.0, zoomFactor * factor);
    }
    if (std::abs (wheel.deltaX) > 0.001f)
    {
        scrollFraction = juce::jlimit (0.0, 1.0, scrollFraction - static_cast<double> (wheel.deltaX) * 0.15);
    }
    repaint();
}
