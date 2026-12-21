#pragma once

#include "model/SessionTypes.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

class Toolbar : public juce::Component
{
public:
    static constexpr int preferredHeight = 46;

    Toolbar();
    ~Toolbar() override = default;

    void setPlaybackMode (PlaybackMode mode);
    void setArmed (bool armed);
    void setStretchSettings (const StretchSettings& settings);
    void setSampleBpm (double bpm);
    void setHostBpm (double bpm);
    void setVelocitySensitive (bool enabled);
    void setPlaying (bool playing);
    void setLooping (bool looping);
    void setWarpLocked (bool locked);

    std::function<void (PlaybackMode)> onPlaybackModeChanged;
    std::function<void (bool)> onArmedToggled;
    std::function<void()> onSetSlicerClicked;
    std::function<void (bool)> onWarpLockToggled;
    std::function<void()> onPlayClicked;
    std::function<void()> onStopClicked;
    std::function<void (bool)> onLoopToggled;
    std::function<void (StretchAlgorithm)> onStretchAlgorithmChanged;
    std::function<void (float)> onStretchRatioChanged;
    std::function<void (float)> onGlobalPitchChanged;
    std::function<void (double)> onSampleBpmChanged;
    std::function<void()> onSyncToDawClicked;
    std::function<void (bool)> onVelocitySensitiveToggled;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    class SegmentButton : public juce::Button
    {
    public:
        explicit SegmentButton (const juce::String& name);

        void setActive (bool shouldBeActive);
        bool isActive() const noexcept { return active; }

        void setAccentColours (juce::Colour fill, juce::Colour border, juce::Colour text);
        void paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    private:
        bool active = false;
        juce::Colour activeFill { 0xff223a47 };
        juce::Colour activeBorder { 0xff5ec2e6 };
        juce::Colour activeText { 0xff5ec2e6 };
    };

    void updateButtonStates();

    PlaybackMode playbackMode = PlaybackMode::Chop;
    bool armed = false;
    StretchSettings stretchSettings;
    bool playing = false;
    bool looping = false;
    bool warpLocked = false;
    bool velocitySensitive = true;

    // Left group
    SegmentButton chopModeButton { "Chop Mode" };
    SegmentButton keyboardModeButton { "Keyboard Mode" };
    SegmentButton armButton { "Arm / Live Slice" };
    SegmentButton setSlicerButton { "Set Slicer" };
    SegmentButton warpLockButton { "Warp Lock: OFF" };
    SegmentButton velocityButton { "Vel: ON" };

    // Middle-right group
    juce::Label bpmLabel;
    juce::Slider bpmSlider;
    SegmentButton syncBpmButton { "Sync" };
    juce::Label pitchLabel;
    juce::Slider pitchSlider;
    double hostBpm = 0.0;
    juce::Label stretchLabel;
    juce::Label ratioLabel;
    SegmentButton varispeedButton { "Varispeed" };
    SegmentButton spectralButton { "Spectral" };

    // Right group
    SegmentButton playButton { "Play" };
    SegmentButton stopButton { "Stop" };
    SegmentButton loopButton { "Loop" };

    // Cached group frames for drawing subtle borders/backgrounds
    juce::Rectangle<int> modeGroupBounds;
    juce::Rectangle<int> stretchGroupBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Toolbar)
};
