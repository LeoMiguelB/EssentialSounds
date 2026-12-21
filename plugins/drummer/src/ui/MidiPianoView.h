#pragma once

#include "model/SessionTypes.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>
#include <unordered_map>
#include <vector>

class MidiPianoView : public juce::Component
{
public:
    MidiPianoView();
    ~MidiPianoView() override = default;

    void setConfig (const InputViewConfig& config);
    void setChops (const std::vector<Chop>& chops, uint32_t selectedChopId, PlaybackMode mode);
    void setNoteActive (int midiNote, bool active);
    void setLearnMode (bool enabled);

    std::function<void (int midiNote)> onNoteOn;
    std::function<void (int midiNote)> onNoteOff;
    std::function<void (int midiNote)> onKeyClickedForLearn;

    void paint (juce::Graphics& g) override;
    void resized() override;

    void mouseDown (const juce::MouseEvent& event) override;
    void mouseDrag (const juce::MouseEvent& event) override;
    void mouseUp (const juce::MouseEvent& event) override;
    void mouseExit (const juce::MouseEvent& event) override;

private:
    struct KeyRect
    {
        int midiNote = 0;
        bool isBlack = false;
        juce::Rectangle<float> bounds;
    };

    static bool isBlackKey (int midiNote) noexcept;
    int getStartNote() const noexcept;
    void rebuildKeyLayout();
    int hitTestKey (juce::Point<float> pos) const noexcept;
    void releaseMouseNote();

    InputViewConfig config_;
    PlaybackMode playbackMode_ = PlaybackMode::Chop;
    uint32_t selectedChopId_ = 0;
    bool learnMode_ = false;

    std::unordered_map<int, uint32_t> noteToChopId_;
    std::array<bool, 128> activeNotes_ {};
    int mouseHeldNote_ = -1;

    std::vector<KeyRect> whiteKeys_;
    std::vector<KeyRect> blackKeys_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiPianoView)
};
