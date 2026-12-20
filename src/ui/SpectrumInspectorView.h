#pragma once

#include "analysis/SpectrumAnalyzer.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

class SpectrumInspectorView final : public juce::Component
{
public:
    static constexpr int preferredHeight = 278;

    SpectrumInspectorView();
    ~SpectrumInspectorView() override = default;

    void setSpectrumCache (std::shared_ptr<const SpectrumCache> newCache);
    void setRangePreset (SpectrumRangePreset preset);
    void setNoteGuideEnabled (bool enabled);
    void setRefSineEnabled (bool enabled);
    void setPlayheadFraction (float fraction);

    std::function<void (float freqHz, bool active)> onReferenceSineChanged;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    void rebuildHeatmapImage();
    void updateHoverFromPoint (juce::Point<int> pt);
    juce::Rectangle<int> getHeatmapArea() const;
    float yToFreqHz (float y) const noexcept;
    float freqHzToY (float freqHz) const noexcept;
    static juce::Colour heatColour (float intensity) noexcept;

    std::shared_ptr<const SpectrumCache> cache;
    SpectrumRangePreset rangePreset = SpectrumRangePreset::Bass;
    bool noteGuideEnabled = true;
    bool refSineEnabled = true;
    bool sineAuditioning = false;
    float playheadFraction = 0.0f;

    juce::Image heatmapImage;

    bool hasHover = false;
    juce::Point<int> hoverPos;
    PitchReadout hoverReadout;

    // Header buttons
    juce::TextButton bassBtn { "Bass" };
    juce::TextButton midBtn  { "Mid" };
    juce::TextButton topBtn  { "Top" };
    juce::TextButton fullBtn { "Full" };
    juce::TextButton noteGuideBtn { "Note Guide: ON (Recall)" };
    juce::TextButton refSineBtn   { "Ref Sine: ON" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectrumInspectorView)
};
