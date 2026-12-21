#pragma once

#include "model/SessionTypes.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdint>
#include <functional>
#include <set>
#include <vector>

class QwertyKeyboardView : public juce::Component
{
public:
    QwertyKeyboardView();
    ~QwertyKeyboardView() override = default;

    void setBaseOctave (int octave);
    int getBaseOctave() const noexcept;

    void setChops (const std::vector<Chop>& chops, uint32_t selectedChopId, PlaybackMode mode);
    void setArmed (bool isArmed);
    void setNoteActive (int midiNote, bool active);

    bool handleKeyDown (const juce::KeyPress& key);
    bool handleKeyUp (int keyCode);

    std::function<void (int midiNote)> onNoteOn;
    std::function<void (int midiNote)> onNoteOff;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;

private:
    struct KeyCap
    {
        juce::Rectangle<float> bounds;
        juce::String label;
        int semitoneOffset = -1; // -1 for octave shift keys
        bool isBlack = false;
        bool isOctaveDown = false;
        bool isOctaveUp = false;
        int keyCode = 0; // uppercase ASCII or punctuation code
    };

    void rebuildLayout();
    int noteForOffset (int semitoneOffset) const noexcept;
    int offsetForKeyCode (int keyCode) const noexcept;
    static juce::String noteName (int midiNote);
    const Chop* findChopForNote (int midiNote) const noexcept;
    int hitTestKeyCap (juce::Point<float> pos) const noexcept;
    void releaseMouseNote();

    int baseOctave = 2; // C2 = MIDI 36
    bool armed = false;
    PlaybackMode playbackMode = PlaybackMode::Chop;
    uint32_t selectedChopId = 0;
    std::vector<Chop> chops;

    std::vector<KeyCap> keyCaps;
    std::set<int> activeNotes;
    std::set<int> heldKeyCodes;
    int mouseHeldNote = -1;
};
