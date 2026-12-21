#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>

class RotaryKnob final : public juce::Component,
                         public juce::SettableTooltipClient
{
public:
    explicit RotaryKnob (const juce::String& label, double minVal, double maxVal, double defaultVal);
    ~RotaryKnob() override = default;

    void setValue (double newValue, bool sendNotification = false);
    double getValue() const noexcept;
    void setSkewFactor (double newSkewFactor);

    std::function<void (double)> onValueChanged;

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseDoubleClick (const juce::MouseEvent& event) override;

private:
    double valueToProportion (double v) const noexcept;
    double proportionToValue (double p) const noexcept;

    juce::String labelText;
    double minValue = 0.0;
    double maxValue = 1.0;
    double defaultValue = 0.0;
    double currentValue = 0.0;
    double skewFactor = 1.0;

    double dragStartProportion = 0.0;
    float dragStartY = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RotaryKnob)
};
