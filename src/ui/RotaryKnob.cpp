#include "RotaryKnob.h"

#include <cmath>

namespace
{
    const juce::Colour kBgColour      { 0xFF16181D };
    const juce::Colour kBorderColour  { 0xFF323744 };
    const juce::Colour kAccentColour  { 0xFF5EC2E6 };
    const juce::Colour kLabelColour   { 0xFF9AA3B5 };

    constexpr float kStartAngle = juce::MathConstants<float>::pi * 1.25f;
    constexpr float kEndAngle   = juce::MathConstants<float>::pi * 2.75f;
    constexpr float kDragPixelsForFullRange = 150.0f;
}

RotaryKnob::RotaryKnob (const juce::String& label, double minVal, double maxVal, double defaultVal)
    : labelText (label),
      minValue (minVal),
      maxValue (juce::jmax (minVal, maxVal)),
      defaultValue (juce::jlimit (minValue, maxValue, defaultVal)),
      currentValue (defaultValue)
{
}

void RotaryKnob::setValue (double newValue, bool sendNotification)
{
    const double clamped = juce::jlimit (minValue, maxValue, newValue);
    if (std::abs (clamped - currentValue) <= 1.0e-12)
        return;

    currentValue = clamped;
    repaint();

    if (sendNotification && onValueChanged)
        onValueChanged (currentValue);
}

double RotaryKnob::getValue() const noexcept
{
    return currentValue;
}

void RotaryKnob::setSkewFactor (double newSkewFactor)
{
    skewFactor = juce::jmax (0.01, newSkewFactor);
    repaint();
}

double RotaryKnob::valueToProportion (double v) const noexcept
{
    const double range = maxValue - minValue;
    if (range <= 0.0)
        return 0.0;

    const double normalized = juce::jlimit (0.0, 1.0, (v - minValue) / range);
    return skewFactor == 1.0 ? normalized : std::pow (normalized, skewFactor);
}

double RotaryKnob::proportionToValue (double p) const noexcept
{
    const double clamped = juce::jlimit (0.0, 1.0, p);
    const double normalized = skewFactor == 1.0 ? clamped : std::pow (clamped, 1.0 / skewFactor);
    return minValue + normalized * (maxValue - minValue);
}

void RotaryKnob::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    constexpr float labelHeight = 16.0f;
    const auto dialBounds = bounds.withTrimmedBottom (labelHeight).reduced (4.0f);
    const float diameter = juce::jmax (8.0f, juce::jmin (dialBounds.getWidth(), dialBounds.getHeight()));
    const float radius = diameter * 0.5f;
    const auto centre = dialBounds.getCentre();

    const float proportion = static_cast<float> (valueToProportion (currentValue));
    const float valueAngle = kStartAngle + proportion * (kEndAngle - kStartAngle);

    // Inner dark-studio body & border
    const auto circleBounds = juce::Rectangle<float> (diameter, diameter).withCentre (centre);
    g.setColour (kBgColour);
    g.fillEllipse (circleBounds);
    g.setColour (kBorderColour);
    g.drawEllipse (circleBounds, 1.5f);

    // Track arc
    const float arcRadius = radius - 3.5f;
    constexpr float strokeThickness = 2.5f;
    const juce::PathStrokeType strokeType (strokeThickness,
                                            juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded);

    juce::Path trackArc;
    trackArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, kStartAngle, kEndAngle, true);
    g.setColour (kBorderColour);
    g.strokePath (trackArc, strokeType);

    // Active value arc
    if (proportion > 0.001f)
    {
        juce::Path valueArc;
        valueArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, kStartAngle, valueAngle, true);
        g.setColour (kAccentColour);
        g.strokePath (valueArc, strokeType);
    }

    // Pointer line
    const float innerR = arcRadius * 0.25f;
    const float outerR = arcRadius - 2.0f;
    const float sinA = std::sin (valueAngle);
    const float cosA = -std::cos (valueAngle);

    g.setColour (kAccentColour);
    g.drawLine (centre.x + sinA * innerR, centre.y + cosA * innerR,
                centre.x + sinA * outerR, centre.y + cosA * outerR,
                2.0f);

    // Label below
    const auto labelBounds = bounds.withTop (bounds.getBottom() - labelHeight);
    g.setColour (kLabelColour);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (labelText, labelBounds, juce::Justification::centred, true);
}

void RotaryKnob::mouseDown (const juce::MouseEvent& event)
{
    dragStartProportion = valueToProportion (currentValue);
    dragStartY = event.position.y;
}

void RotaryKnob::mouseDrag (const juce::MouseEvent& event)
{
    const float deltaY = dragStartY - event.position.y;
    const double sensitivity = event.mods.isShiftDown() ? (kDragPixelsForFullRange * 4.0) : kDragPixelsForFullRange;
    const double newProportion = juce::jlimit (0.0, 1.0, dragStartProportion + static_cast<double> (deltaY) / sensitivity);
    setValue (proportionToValue (newProportion), true);
}

void RotaryKnob::mouseDoubleClick (const juce::MouseEvent&)
{
    setValue (defaultValue, true);
}
