#include "PluginEditor.h"
#include "util/DiagnosticsLog.h"

E1073AudioProcessorEditor::E1073AudioProcessorEditor(E1073AudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lnf);
    setSize(1040, 310);

    e1073::DiagnosticsLog::instance().log(e1073::LogCategory::Ui,
        "Editor opened. Log path: " + e1073::DiagnosticsLog::instance().getLogFile().getFullPathName());

    auto& apvts = processor.getAPVTS();

    // Top utility bar
    osButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF1F2933));
    osButton.setColour(juce::TextButton::textColourOffId, e1073::ui::kAmber);
    osButton.setTooltip("Oversampling (2x / 4x / 8x)\nRuns saturation and the 12 kHz shelf at a higher sample rate to eliminate harsh digital aliasing.\n4x is the sweet spot; 8x is cleanest for mastering.");
    osButton.onClick = [this]
    {
        if (auto* param = processor.getAPVTS().getParameter(e1073::paramId::oversampling))
        {
            const int cur = static_cast<int>(std::lround(processor.getAPVTS().getRawParameterValue(e1073::paramId::oversampling)->load()));
            const int next = (cur + 1) % 3;
            param->setValueNotifyingHost(static_cast<float>(next) / 2.0f);
        }
    };
    addAndMakeVisible(osButton);

    configureButton(driftBtn,  "DRIFT",  "FF7CC49B");
    configureButton(noiseBtn,  "NOISE",  "FFD8A44C");
    configureButton(bypassBtn, "BYPASS", "FFD94B43");
    driftBtn.setTooltip("Analog Component Drift\nAdds tiny realistic L/R differences (~1%) in filter corners, Q, and bias—just like two real 1970 hardware units.\nGives stereo tracks subtle width and aliveness.");
    noiseBtn.setTooltip("Analog Noise Floor\nAdds a very quiet, gain-dependent analog hiss floor (OFF by default).\nTurn ON if you want subtle vintage console noise.");
    bypassBtn.setTooltip("Global Bypass\nPasses the input straight through untouched so you can honestly A/B against your dry track or Slate FG-N.");
    driftAtt  = std::make_unique<ButtonAttachment>(apvts, e1073::paramId::drift,  driftBtn);
    noiseAtt  = std::make_unique<ButtonAttachment>(apvts, e1073::paramId::noise,  noiseBtn);
    bypassAtt = std::make_unique<ButtonAttachment>(apvts, e1073::paramId::bypass, bypassBtn);

    // Input / Preamp
    configureKnob(lineGainKnob, true);
    configureKnob(micGainKnob, true);
    lineGainKnob.setTooltip("Preamp Gain — Line Mode (-10 to +20 dB, 5 dB steps)\nNot just volume! Turning this up reduces negative feedback in the BA283/BA284 Class A stages,\nbringing out warm even-order (2nd) harmonics and gentle saturation.\nTip: Push GAIN up and pull OUTPUT down to add color without getting louder.");
    micGainKnob.setTooltip("Preamp Gain — Mic Mode (+20 to +80 dB, 5 dB steps)\nDrives the preamp harder with richer Class A saturation and iron thickness.\nInternally calibrated so it stays playable in a DAW without blowing out your speakers.");
    lineGainAtt = std::make_unique<SliderAttachment>(apvts, e1073::paramId::lineGain, lineGainKnob);
    micGainAtt  = std::make_unique<SliderAttachment>(apvts, e1073::paramId::micGain,  micGainKnob);

    configureButton(micLineBtn,   "LINE");
    configureButton(impedanceBtn, "300 \xCE\xA9");
    configureButton(padBtn,       "PAD");
    configureButton(polarityBtn,  "\xC3\x98 INV");
    micLineBtn.setTooltip("Input Mode (LINE / MIC)\nLINE: Cleaner, high-headroom input (10 kOhm) ideal for mix buses and stems.\nMIC: Hotter transformer-coupled input with more saturation character.");
    impedanceBtn.setTooltip("Mic Input Impedance (1.2 kOhm / 300 Ohm)\nActive in MIC mode. Switching to 300 Ohm loads the input transformer harder,\nsubtly damping the very top end and thickening low-mids.");
    padBtn.setTooltip("Input Pad (-20 dB)\nDrops the level BEFORE hitting the input transformer.\nUseful if a hot track slams the preamp too hard and you want to drive the red knob higher.");
    polarityBtn.setTooltip("Polarity / Phase Invert (180 deg)\nFlips the waveform upside down. Handy for multi-mic drums (e.g. snare top + bottom)\nor layered instruments that sound thin/hollow from phase cancellation.");
    micLineAtt   = std::make_unique<ButtonAttachment>(apvts, e1073::paramId::micMode,      micLineBtn);
    impedanceAtt = std::make_unique<ButtonAttachment>(apvts, e1073::paramId::lowImpedance, impedanceBtn);
    padAtt       = std::make_unique<ButtonAttachment>(apvts, e1073::paramId::pad,          padBtn);
    polarityAtt  = std::make_unique<ButtonAttachment>(apvts, e1073::paramId::polarity,     polarityBtn);

    // High Shelf (12 kHz)
    configureKnob(highGainKnob);
    highGainKnob.setTooltip("High Shelf (B205 — Fixed 12 kHz, +/-16 dB)\nA broad analog shelf that lifts both airy highs and upstream Class A harmonics.\nTip: Even +1 to +3 dB adds sparkle—pushing hard reaches down into 3-6 kHz and can turn aggressive.");
    highGainAtt = std::make_unique<SliderAttachment>(apvts, e1073::paramId::highGain, highGainKnob);

    // Mid Bell (dual-concentric selector + gain)
    configureKnob(midFreqKnob, false, false, true);
    configureKnob(midGainKnob, false, true);
    midFreqKnob.setTooltip("Mid Bell Frequency (B211 Inductor)\nClassic fixed frequencies: OFF, 360, 700, 1.6k, 3.2k, 4.8k, 7.2k Hz.\nTry 4.8 kHz for snare crack, 360 Hz to dip boxiness, or 1.6-3.2 kHz for vocal presence.");
    midGainKnob.setTooltip("Mid Bell Gain (+/-18 dB, Proportional Q)\nUses a tapped magnetic inductor model: small boosts/cuts stay wide and musical,\nwhile big boosts tighten naturally to carve out assertive midrange punch.");
    midFreqAtt = std::make_unique<SliderAttachment>(apvts, e1073::paramId::midFreq, midFreqKnob);
    midGainAtt = std::make_unique<SliderAttachment>(apvts, e1073::paramId::midGain, midGainKnob);

    // Low Shelf (dual-concentric selector + gain)
    configureKnob(lowFreqKnob, false, false, true);
    configureKnob(lowGainKnob, false, true);
    lowFreqKnob.setTooltip("Low Shelf Frequency (B205 RC Network)\nFixed corners: OFF, 35, 60, 110, 220 Hz.\nTry 60 Hz paired with the 50 Hz HPF for the classic tight kick-drum punch bump!");
    lowGainKnob.setTooltip("Low Shelf Gain (+/-16 dB)\nBroad, gentle ~6 dB/oct shelf that adds foundational weight without sounding boomy.\nBoosts feed directly into the LO1166 output iron for warm low-end density.");
    lowFreqAtt = std::make_unique<SliderAttachment>(apvts, e1073::paramId::lowFreq, lowFreqKnob);
    lowGainAtt = std::make_unique<SliderAttachment>(apvts, e1073::paramId::lowGain, lowGainKnob);

    // HPF + EQL toggle
    configureKnob(hpfKnob, false, false, true);
    hpfKnob.setTooltip("High-Pass Filter (B182 — 18 dB/oct)\nSteep 3rd-order roll-off: OFF, 50, 80, 160, 300 Hz.\nClears muddy sub-rumble before hitting the output transformer.\nPro tip: Engage 50 Hz while boosting the 60 Hz Low Shelf for focused chest punch.");
    hpfAtt = std::make_unique<SliderAttachment>(apvts, e1073::paramId::hpfFreq, hpfKnob);
    configureButton(eqlBtn, "EQL ON");
    eqlBtn.setTooltip("EQ In/Out (EQL)\nBypasses the 3-band EQ and High-Pass Filter while keeping the preamp and iron transformers active.\nGreat for using E1073 purely as a warm analog color box.");
    eqlAtt = std::make_unique<ButtonAttachment>(apvts, e1073::paramId::eqEnabled, eqlBtn);

    // Output + Meter
    configureKnob(outputKnob, false, true);
    outputKnob.setTooltip("Output Level Trim (-24 to +12 dB)\nContinuous trim before the LO1166 output transformer.\nUse this to level-match your sound when driving the red GAIN knob hard.");
    outputAtt = std::make_unique<SliderAttachment>(apvts, e1073::paramId::outputDb, outputKnob);
    vuMeter.setTooltip("Output Peak / VU Meter\nShows signal level leaving the LO1166 output stage (-48 dB to +3 dB).\nGreen = healthy · Amber = sweet spot · Red = hot saturation.");
    addAndMakeVisible(vuMeter);

    // Labels
    auto setupLabel = [this](juce::Label& l, float size, juce::Colour col, juce::Font::FontStyleFlags style)
    {
        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::textColourId, col);
        l.setFont(juce::FontOptions(size, style));
        addAndMakeVisible(l);
    };
    setupLabel(gainLabel,    11.0f, e1073::ui::kTextBright, juce::Font::bold);
    setupLabel(gainSubLabel,  9.5f, e1073::ui::kTextMuted,  juce::Font::plain);
    setupLabel(highLabel,    11.0f, e1073::ui::kTextBright, juce::Font::bold);
    setupLabel(midLabel,     11.0f, e1073::ui::kTextBright, juce::Font::bold);
    setupLabel(lowLabel,     11.0f, e1073::ui::kTextBright, juce::Font::bold);
    setupLabel(hpfLabel,     11.0f, e1073::ui::kTextBright, juce::Font::bold);
    setupLabel(outLabel,     11.0f, e1073::ui::kTextBright, juce::Font::bold);

    updateDynamicLabels();
    startTimerHz(24);
}

E1073AudioProcessorEditor::~E1073AudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void E1073AudioProcessorEditor::configureKnob(juce::Slider& s, bool isRed, bool isConcentric, bool isSilverCap)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.getProperties().set("isRed", isRed);
    s.getProperties().set("isConcentric", isConcentric);
    s.getProperties().set("isSilverCap", isSilverCap);
    addAndMakeVisible(s);
}

void E1073AudioProcessorEditor::configureButton(juce::ToggleButton& b, const juce::String& text, const juce::String& accentHex)
{
    b.setButtonText(text);
    b.getProperties().set("accentHex", accentHex);
    addAndMakeVisible(b);
}

void E1073AudioProcessorEditor::paint(juce::Graphics& g)
{
    // Main faceplate
    g.fillAll(e1073::ui::kFaceplate);

    // Top utility bar
    g.setColour(e1073::ui::kBgBar);
    g.fillRect(0, 0, getWidth(), 40);
    g.setColour(juce::Colour(0xFF1A232C));
    g.drawLine(0.0f, 40.0f, static_cast<float>(getWidth()), 40.0f, 1.0f);

    g.setColour(juce::Colour(0xFFF0F4F8));
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText("E1073", 20, 10, 72, 20, juce::Justification::centredLeft);

    g.setColour(e1073::ui::kTextMuted);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("CLASS A PREAMP & INDUCTOR EQ", 82, 11, 260, 18, juce::Justification::centredLeft);

    // Rack mounting screw dots
    g.setColour(juce::Colour(0xFF1A222A));
    for (auto pt : { juce::Point<float>(15, 55), juce::Point<float>(1025, 55),
                     juce::Point<float>(15, 295), juce::Point<float>(1025, 295) })
    {
        g.fillEllipse(pt.x - 5, pt.y - 5, 10, 10);
        g.setColour(juce::Colour(0xFF4F6070));
        g.drawEllipse(pt.x - 5, pt.y - 5, 10, 10, 1.0f);
        g.setColour(juce::Colour(0xFF1A222A));
    }

    // 6 recessed section panels matching the Penpot wireframe
    struct Sec { const char* title; const char* tag; int x; int w; };
    constexpr Sec secs[] = {
        { "INPUT / PREAMP", "BA283 / BA284",     26, 222 },
        { "HIGH SHELF",     "B205 · 12 kHz",    258, 120 },
        { "MID BELL",       "B211 · INDUCTOR",  388, 152 },
        { "LOW SHELF",      "B205 · RC",        550, 152 },
        { "HIGH PASS",      "B182 · 18 dB/oct", 712, 124 },
        { "OUTPUT",         "LO1166 IRON",      846, 168 },
    };

    for (const auto& s : secs)
    {
        const auto r = juce::Rectangle<float>(static_cast<float>(s.x), 54.0f, static_cast<float>(s.w), 214.0f);
        g.setColour(e1073::ui::kPanelFill);
        g.fillRoundedRectangle(r, 5.0f);
        g.setColour(e1073::ui::kPanelBorder);
        g.drawRoundedRectangle(r, 5.0f, 1.0f);

        g.setColour(juce::Colour(0xFFDCE5EE));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText(s.title, s.x + 6, 62, s.w - 12, 14, juce::Justification::centred);

        g.setColour(e1073::ui::kTextMuted);
        g.setFont(juce::FontOptions(8.5f, juce::Font::bold));
        g.drawText(s.tag, s.x + 6, 76, s.w - 12, 12, juce::Justification::centred);
    }

    // Bottom signal flow strip
    g.setColour(e1073::ui::kBgBar);
    g.fillRect(0, 278, getWidth(), 32);
    g.setColour(juce::Colour(0xFF1A232C));
    g.drawLine(0.0f, 278.0f, static_cast<float>(getWidth()), 278.0f, 1.0f);

    g.setColour(e1073::ui::kTextMuted);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("SIGNAL FLOW:  INPUT XFORMER  ->  BA283/284 PREAMP  ->  B182 HPF  ->  B205 SHELVES  ->  B211 MID INDUCTOR  ->  OUTPUT DRIVER  ->  LO1166 IRON",
               24, 286, 992, 16, juce::Justification::centred);

    // Subtle VU caption
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.drawText("VU", 962, 240, 36, 12, juce::Justification::centred);
    g.drawText("FIXED 12 kHz", 262, 232, 112, 12, juce::Justification::centred);
    g.drawText("FREQ / GAIN",  396, 242, 136, 12, juce::Justification::centred);
    g.drawText("FREQ / GAIN",  558, 242, 136, 12, juce::Justification::centred);
}

void E1073AudioProcessorEditor::resized()
{
    // Top utility bar pills
    osButton.setBounds(706, 10, 62, 20);
    driftBtn.setBounds(776, 10, 74, 20);
    noiseBtn.setBounds(858, 10, 78, 20);
    bypassBtn.setBounds(944, 10, 74, 20);

    // Input / Preamp
    lineGainKnob.setBounds(52, 114, 92, 92);
    micGainKnob.setBounds(52, 114, 92, 92);
    gainLabel.setBounds(34, 212, 128, 16);
    gainSubLabel.setBounds(30, 228, 136, 14);

    micLineBtn.setBounds(168, 118, 64, 22);
    impedanceBtn.setBounds(168, 148, 64, 22);
    padBtn.setBounds(168, 178, 64, 22);
    polarityBtn.setBounds(168, 208, 64, 22);

    // High Shelf
    highGainKnob.setBounds(278, 120, 80, 80);
    highLabel.setBounds(262, 212, 112, 16);

    // Mid Bell (small freq knob above gain ring readout + main gain knob)
    midFreqKnob.setBounds(404, 102, 42, 42);
    midGainKnob.setBounds(440, 122, 84, 84);
    midLabel.setBounds(396, 222, 136, 16);

    // Low Shelf
    lowFreqKnob.setBounds(566, 102, 42, 42);
    lowGainKnob.setBounds(602, 122, 84, 84);
    lowLabel.setBounds(558, 222, 136, 16);

    // High Pass + EQL toggle
    hpfKnob.setBounds(740, 116, 68, 68);
    hpfLabel.setBounds(718, 198, 112, 16);
    eqlBtn.setBounds(740, 230, 68, 22);

    // Output + Meter
    outputKnob.setBounds(864, 120, 80, 80);
    outLabel.setBounds(852, 212, 104, 16);
    vuMeter.setBounds(968, 108, 24, 128);
}

void E1073AudioProcessorEditor::timerCallback()
{
    e1073::DiagnosticsLog::instance().flushTelemetry();
    vuMeter.setLevel(processor.getMeterPeak());
    updateDynamicLabels();
}

void E1073AudioProcessorEditor::updateDynamicLabels()
{
    auto& apvts = processor.getAPVTS();

    const bool isMic = apvts.getRawParameterValue(e1073::paramId::micMode)->load() > 0.5f;
    lineGainKnob.setVisible(!isMic);
    micGainKnob.setVisible(isMic);
    micLineBtn.setButtonText(isMic ? "MIC" : "LINE");
    impedanceBtn.setEnabled(isMic);

    const float gVal = isMic
        ? apvts.getRawParameterValue(e1073::paramId::micGain)->load()
        : apvts.getRawParameterValue(e1073::paramId::lineGain)->load();
    gainLabel.setText("GAIN", juce::dontSendNotification);
    gainSubLabel.setText((isMic ? "MIC " : "LINE ") + juce::String(gVal >= 0.0f ? "+" : "")
                         + juce::String(static_cast<int>(std::lround(gVal))) + " dB",
                         juce::dontSendNotification);

    const int osIdx = static_cast<int>(std::lround(apvts.getRawParameterValue(e1073::paramId::oversampling)->load()));
    static const char* kOsNames[] = { "OS: 2x", "OS: 4x", "OS: 8x" };
    osButton.setButtonText(kOsNames[std::clamp(osIdx, 0, 2)]);

    const float hiG = apvts.getRawParameterValue(e1073::paramId::highGain)->load();
    highLabel.setText((hiG >= 0.0f ? "+" : "") + juce::String(hiG, 1) + " dB", juce::dontSendNotification);

    static const char* kMidNames[] = { "OFF", "360", "700", "1.6k", "3.2k", "4.8k", "7.2k" };
    const int midIdx = std::clamp(static_cast<int>(std::lround(apvts.getRawParameterValue(e1073::paramId::midFreq)->load())), 0, 6);
    const float midG = apvts.getRawParameterValue(e1073::paramId::midGain)->load();
    midLabel.setText(juce::String(kMidNames[midIdx]) + " / " + (midG >= 0.0f ? "+" : "") + juce::String(midG, 1),
                     juce::dontSendNotification);

    static const char* kLowNames[] = { "OFF", "35 Hz", "60 Hz", "110 Hz", "220 Hz" };
    const int lowIdx = std::clamp(static_cast<int>(std::lround(apvts.getRawParameterValue(e1073::paramId::lowFreq)->load())), 0, 4);
    const float lowG = apvts.getRawParameterValue(e1073::paramId::lowGain)->load();
    lowLabel.setText(juce::String(kLowNames[lowIdx]) + " / " + (lowG >= 0.0f ? "+" : "") + juce::String(lowG, 1),
                     juce::dontSendNotification);

    static const char* kHpfNames[] = { "OFF", "50 Hz", "80 Hz", "160 Hz", "300 Hz" };
    const int hpfIdx = std::clamp(static_cast<int>(std::lround(apvts.getRawParameterValue(e1073::paramId::hpfFreq)->load())), 0, 4);
    hpfLabel.setText(kHpfNames[hpfIdx], juce::dontSendNotification);

    const bool eqOn = apvts.getRawParameterValue(e1073::paramId::eqEnabled)->load() > 0.5f;
    eqlBtn.setButtonText(eqOn ? "EQL ON" : "EQL OFF");

    const float outG = apvts.getRawParameterValue(e1073::paramId::outputDb)->load();
    outLabel.setText((outG >= 0.0f ? "+" : "") + juce::String(outG, 1) + " dB", juce::dontSendNotification);
}
