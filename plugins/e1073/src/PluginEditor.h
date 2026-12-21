#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "ui/NeveControls.h"

class E1073AudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit E1073AudioProcessorEditor(E1073AudioProcessor&);
    ~E1073AudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateDynamicLabels();
    void configureKnob(juce::Slider& s, bool isRed = false, bool isConcentric = false, bool isSilverCap = false);
    void configureButton(juce::ToggleButton& b, const juce::String& text, const juce::String& accentHex = "FFD8A44C");

    E1073AudioProcessor& processor;
    e1073::ui::NeveLookAndFeel lnf;
    juce::TooltipWindow tooltipWindow { this, 350 };

    // Top utility bar controls
    juce::TextButton osButton { "OS: 4x" };
    juce::ToggleButton driftBtn, noiseBtn, bypassBtn;

    // Input / Preamp controls
    juce::Slider lineGainKnob, micGainKnob;
    juce::ToggleButton micLineBtn, impedanceBtn, padBtn, polarityBtn;

    // Classic single-mid 1073 EQ & HPF controls
    juce::Slider highGainKnob;
    juce::Slider midFreqKnob, midGainKnob;
    juce::Slider lowFreqKnob, lowGainKnob;
    juce::Slider hpfKnob;
    juce::ToggleButton eqlBtn;

    // Output & VU meter
    juce::Slider outputKnob;
    e1073::ui::LedVuMeter vuMeter;

    // Dynamic readout labels
    juce::Label gainLabel, gainSubLabel;
    juce::Label highLabel, midLabel, lowLabel, hpfLabel, outLabel;

    // APVTS attachments
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> lineGainAtt, micGainAtt;
    std::unique_ptr<SliderAttachment> highGainAtt, midFreqAtt, midGainAtt, lowFreqAtt, lowGainAtt, hpfAtt, outputAtt;
    std::unique_ptr<ButtonAttachment> micLineAtt, impedanceAtt, padAtt, polarityAtt, eqlAtt;
    std::unique_ptr<ButtonAttachment> driftAtt, noiseAtt, bypassAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(E1073AudioProcessorEditor)
};
