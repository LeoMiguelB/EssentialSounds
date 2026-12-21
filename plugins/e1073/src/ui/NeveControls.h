#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace e1073::ui
{
    // Shared palette matching the Penpot wireframe (RAF blue-grey Neve faceplate).
    inline const juce::Colour kBgBar       { 0xFF202A34 };
    inline const juce::Colour kFaceplate   { 0xFF2C3946 };
    inline const juce::Colour kPanelFill   { 0xFF31404E };
    inline const juce::Colour kPanelBorder { 0xFF425466 };
    inline const juce::Colour kTextBright  { 0xFFE6ECF2 };
    inline const juce::Colour kTextMuted   { 0xFF8EA2B5 };
    inline const juce::Colour kAmber       { 0xFFD8A44C };
    inline const juce::Colour kGreen       { 0xFF7CC49B };
    inline const juce::Colour kRedOuter    { 0xFF8E1F1F };
    inline const juce::Colour kRedCap      { 0xFFC93333 };
    inline const juce::Colour kSilver      { 0xFFBFC8D1 };
    inline const juce::Colour kCharcoal    { 0xFF1E242B };

    class NeveLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                              float pos, float startAngle, float endAngle,
                              juce::Slider& slider) override
        {
            const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                       static_cast<float>(w), static_cast<float>(h)).reduced(6.0f);
            const float radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto centre = bounds.getCentre();
            const float angle = startAngle + pos * (endAngle - startAngle);

            const bool isRed        = slider.getProperties().getWithDefault("isRed", false);
            const bool isConcentric = slider.getProperties().getWithDefault("isConcentric", false);
            const bool isSilverCap  = slider.getProperties().getWithDefault("isSilverCap", false);

            // Tick dots around top arc
            constexpr int numTicks = 7;
            g.setColour(juce::Colour(0xFF8FA2B4));
            for (int i = 0; i < numTicks; ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
                const float a = startAngle + t * (endAngle - startAngle) - juce::MathConstants<float>::halfPi;
                const float tx = centre.x + std::cos(a) * (radius + 5.0f);
                const float ty = centre.y + std::sin(a) * (radius + 5.0f);
                g.fillEllipse(tx - 1.5f, ty - 1.5f, 3.0f, 3.0f);
            }

            // Base shadow ring
            g.setColour(juce::Colour(0xFF1A222A));
            g.fillEllipse(centre.x - radius - 2.0f, centre.y - radius - 2.0f, (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f);

            // Outer skirt
            const juce::Colour skirtCol = isRed ? kRedOuter : (isConcentric ? kSilver : (isSilverCap ? kSilver : juce::Colour(0xFF4A5A6B)));
            g.setColour(skirtCol);
            g.fillEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
            g.setColour(juce::Colour(0xFF1F2831));
            g.drawEllipse(centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f, 1.5f);

            // Inner cap
            const float innerRatio = isConcentric ? 0.64f : 0.72f;
            const float ir = radius * innerRatio;
            const juce::Colour capCol = isRed ? kRedCap : (isSilverCap ? juce::Colour(0xFF3B4A59) : kCharcoal);
            g.setColour(capCol);
            g.fillEllipse(centre.x - ir, centre.y - ir, ir * 2.0f, ir * 2.0f);
            g.setColour(isConcentric ? juce::Colour(0xFF526273) : juce::Colour(0xFF182028));
            g.drawEllipse(centre.x - ir, centre.y - ir, ir * 2.0f, ir * 2.0f, 1.2f);

            // Indicator dot on cap
            const float indR = ir * 0.62f;
            const float ix = centre.x + std::sin(angle) * indR;
            const float iy = centre.y - std::cos(angle) * indR;
            g.setColour(juce::Colour(0xFFF2F6FA));
            g.fillEllipse(ix - 2.6f, iy - 2.6f, 5.2f, 5.2f);
        }

        void drawToggleButton(juce::Graphics& g, juce::ToggleButton& btn,
                              bool shouldDrawButtonAsHighlighted, bool) override
        {
            const auto r = btn.getLocalBounds().toFloat().reduced(0.5f);
            const bool on = btn.getToggleState();
            const juce::Colour accent = juce::Colour::fromString(
                btn.getProperties().getWithDefault("accentHex", "FFD8A44C").toString());

            g.setColour(on ? juce::Colour(0xFF1F2933) : juce::Colour(0xFF222E39));
            g.fillRoundedRectangle(r, 4.0f);

            g.setColour(on ? accent : (shouldDrawButtonAsHighlighted ? kSilver : juce::Colour(0xFF465869)));
            g.drawRoundedRectangle(r, 4.0f, 1.0f);

            g.setColour(on ? accent : juce::Colour(0xFFA7B6C4));
            g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
            g.drawText(btn.getButtonText(), btn.getLocalBounds(), juce::Justification::centred, false);
        }
    };

    class LedVuMeter : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        void setLevel(float peakLinear) noexcept
        {
            const float db = 20.0f * std::log10(std::max(peakLinear, 1.0e-5f));
            // Map -48 dB .. +3 dB into [0, 1]
            const float target = std::clamp((db + 48.0f) / 51.0f, 0.0f, 1.0f);
            if (target > smoothedLevel)
                smoothedLevel = target;
            else
                smoothedLevel *= 0.82f;
            repaint();
        }

        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat();
            g.setColour(juce::Colour(0xFF182028));
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(kPanelBorder);
            g.drawRoundedRectangle(r, 4.0f, 1.0f);

            constexpr int numSegs = 9;
            const float padX = 5.0f;
            const float padY = 6.0f;
            const float segW = r.getWidth() - padX * 2.0f;
            const float step = (r.getHeight() - padY * 2.0f) / static_cast<float>(numSegs);
            const float segH = step - 3.5f;

            for (int i = 0; i < numSegs; ++i)
            {
                const int fromBottom = (numSegs - 1) - i;
                const float thresh = static_cast<float>(fromBottom + 1) / static_cast<float>(numSegs);
                const bool lit = smoothedLevel >= thresh * 0.92f;

                juce::Colour c(0xFF5CB87A);
                if (i <= 1) c = juce::Colour(0xFFD94B43);
                else if (i <= 3) c = juce::Colour(0xFFE0A442);

                g.setColour(c.withAlpha(lit ? 1.0f : 0.22f));
                g.fillRoundedRectangle(r.getX() + padX, r.getY() + padY + i * step, segW, segH, 2.0f);
            }
        }

    private:
        float smoothedLevel = 0.0f;
    };
}
