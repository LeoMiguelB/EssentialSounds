#pragma once

#include "model/SampleAsset.h"
#include "model/SessionTypes.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

class TimelineView final : public juce::Component
{
public:
    TimelineView() = default;
    ~TimelineView() override = default;

    void setSample (std::shared_ptr<const SampleAsset> newSample);
    void setChops (const std::vector<Chop>& newChops, uint32_t newSelectedId);
    void setWarpMarkers (const std::vector<WarpMarker>& markers);
    void setWarpLocked (bool locked);
    void setPlayheadSample (int samplePos);
    void setActiveChop (uint32_t chopId, int activeSamplePos);
    void setArmed (bool isArmed);
    void zoomIn();
    void zoomOut();
    void resetZoom();

    std::function<void (uint32_t chopId)> onChopSelected;
    std::function<void (int samplePos)> onAddChopAtSample;
    std::function<void (uint32_t chopId, int newStart, int newEnd)> onChopTrimmed;
    std::function<void (const std::vector<WarpMarker>&)> onWarpMarkersChanged;
    std::function<void (int samplePos)> onPlayheadScrubbed;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    enum class DragKind
    {
        None,
        ChopStart,
        ChopEnd,
        WarpMarker,
        ScrubPlayhead
    };

    void rebuildPeakCache();
    juce::Rectangle<int> getRulerArea() const;
    juce::Rectangle<int> getWaveArea() const;
    float sampleToX (int samplePos) const noexcept;
    int xToSample (float x) const noexcept;
    int getVisibleSampleStart() const noexcept;
    int getVisibleSampleCount() const noexcept;
    static juce::String midiNoteName (int midiNote);

    std::shared_ptr<const SampleAsset> sample;
    std::vector<Chop> chops;
    std::vector<WarpMarker> warpMarkers;
    uint32_t selectedChopId = 0;
    uint32_t activeChopId = 0;
    int activeChopSample = -1;
    bool warpLocked = false;
    bool armed = false;
    int playheadSample = 0;

    // Horizontal zoom/scroll
    double zoomFactor = 1.0;    // 1.0 = fit entire sample
    double scrollFraction = 0.0; // [0, 1]

    // Monochrome waveform min/max peak buckets
    struct PeakPair { float minV = 0.0f; float maxV = 0.0f; };
    std::vector<PeakPair> peakCache;
    static constexpr int kPeakBuckets = 2048;

    // Active drag state
    DragKind dragKind = DragKind::None;
    uint32_t dragChopId = 0;
    int dragStartSample = 0;
    int dragEndSample = 0;
    int dragWarpIndex = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TimelineView)
};
