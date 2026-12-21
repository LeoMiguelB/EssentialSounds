#include "ui/QwertyKeyboardView.h"

#include <algorithm>
#include <array>
#include <cctype>

namespace
{
constexpr int kMinOctave = -1;
constexpr int kMaxOctave = 8;

const juce::Colour kPanelBg (0xff1e2128);
const juce::Colour kPanelBorder (0xff323744);
const juce::Colour kWhiteCapBg (0xff2b303a);
const juce::Colour kWhiteCapMappedBg (0xff343b49);
const juce::Colour kBlackCapBg (0xff171a20);
const juce::Colour kBlackCapMappedBg (0xff242934);
const juce::Colour kOctCapBg (0xff252932);
const juce::Colour kCapBorder (0xff3e4555);
const juce::Colour kActiveAccent (0xff5ec2e6);
const juce::Colour kArmedAccent (0xfff06a6a);
const juce::Colour kTextPrimary (0xffe8ecf4);
const juce::Colour kTextMuted (0xff8a94a6);
const juce::Colour kTextDark (0xff111419);

int normalizeKeyCode (int keyCode) noexcept
{
    if (keyCode >= 'a' && keyCode <= 'z')
        return std::toupper (keyCode);
    return keyCode;
}
} // namespace

QwertyKeyboardView::QwertyKeyboardView()
{
    setWantsKeyboardFocus (false);
    rebuildLayout();
}

void QwertyKeyboardView::setBaseOctave (int octave)
{
    const int clamped = std::clamp (octave, kMinOctave, kMaxOctave);
    if (baseOctave == clamped)
        return;

    baseOctave = clamped;
    repaint();
}

int QwertyKeyboardView::getBaseOctave() const noexcept
{
    return baseOctave;
}

void QwertyKeyboardView::setChops (const std::vector<Chop>& newChops,
                                   uint32_t newSelectedChopId,
                                   PlaybackMode mode)
{
    chops = newChops;
    selectedChopId = newSelectedChopId;
    playbackMode = mode;
    repaint();
}

void QwertyKeyboardView::setArmed (bool isArmed)
{
    if (armed == isArmed)
        return;

    armed = isArmed;
    repaint();
}

void QwertyKeyboardView::setNoteActive (int midiNote, bool active)
{
    if (active)
        activeNotes.insert (midiNote);
    else
        activeNotes.erase (midiNote);
    repaint();
}

bool QwertyKeyboardView::handleKeyDown (const juce::KeyPress& key)
{
    const int code = normalizeKeyCode (key.getKeyCode());

    if (code == 'Z')
    {
        if (heldKeyCodes.insert (code).second)
            setBaseOctave (baseOctave - 1);
        return true;
    }

    if (code == 'X')
    {
        if (heldKeyCodes.insert (code).second)
            setBaseOctave (baseOctave + 1);
        return true;
    }

    const int offset = offsetForKeyCode (code);
    if (offset < 0)
        return false;

    // Suppress key-repeat spam
    if (! heldKeyCodes.insert (code).second)
        return true;

    const int midiNote = noteForOffset (offset);
    if (midiNote >= 0 && midiNote <= 127)
    {
        activeNotes.insert (midiNote);
        repaint();
        if (onNoteOn)
            onNoteOn (midiNote);
    }
    return true;
}

bool QwertyKeyboardView::handleKeyUp (int keyCode)
{
    const int code = normalizeKeyCode (keyCode);

    if (code == 'Z' || code == 'X')
    {
        heldKeyCodes.erase (code);
        return true;
    }

    const int offset = offsetForKeyCode (code);
    if (offset < 0)
        return false;

    if (heldKeyCodes.erase (code) == 0)
        return false;

    const int midiNote = noteForOffset (offset);
    if (midiNote >= 0 && midiNote <= 127)
    {
        activeNotes.erase (midiNote);
        repaint();
        if (onNoteOff)
            onNoteOff (midiNote);
    }
    return true;
}

void QwertyKeyboardView::rebuildLayout()
{
    keyCaps.clear();

    const auto area = getLocalBounds().toFloat().reduced (10.0f);
    if (area.getWidth() < 120.0f || area.getHeight() < 50.0f)
        return;

    const float gap = 5.0f;
    const float statusWidth = std::clamp (area.getWidth() * 0.19f, 110.0f, 165.0f);
    const float octaveColWidth = std::clamp (area.getWidth() * 0.08f, 44.0f, 60.0f);

    const float keysLeft = area.getX() + octaveColWidth + gap * 2.0f;
    const float keysRight = area.getRight() - statusWidth - gap * 2.0f;
    const float keysWidth = std::max (200.0f, keysRight - keysLeft);

    const float rowHeight = (area.getHeight() - gap) * 0.5f;
    const float topY = area.getY();
    const float bottomY = topY + rowHeight + gap;

    // Octave shift caps on left
    keyCaps.push_back ({
        { area.getX(), bottomY, octaveColWidth, rowHeight },
        "Z",
        -1,
        false,
        true,
        false,
        'Z'
    });
    keyCaps.push_back ({
        { area.getX(), topY, octaveColWidth, rowHeight },
        "X",
        -1,
        false,
        false,
        true,
        'X'
    });

    // White-key row: A(0), S(2), D(4), F(5), G(7), H(9), J(11), K(12), L(14), ;(16)
    struct WhiteSpec
    {
        const char* label;
        int offset;
        int keyCode;
    };
    constexpr std::array<WhiteSpec, 10> kWhiteKeys { {
        { "A", 0, 'A' },
        { "S", 2, 'S' },
        { "D", 4, 'D' },
        { "F", 5, 'F' },
        { "G", 7, 'G' },
        { "H", 9, 'H' },
        { "J", 11, 'J' },
        { "K", 12, 'K' },
        { "L", 14, 'L' },
        { ";", 16, ';' }
    } };

    const int numWhite = static_cast<int> (kWhiteKeys.size());
    const float whiteW = (keysWidth - gap * static_cast<float> (numWhite - 1)) / static_cast<float> (numWhite);

    for (int i = 0; i < numWhite; ++i)
    {
        const float x = keysLeft + static_cast<float> (i) * (whiteW + gap);
        keyCaps.push_back ({
            { x, bottomY, whiteW, rowHeight },
            kWhiteKeys[static_cast<size_t> (i)].label,
            kWhiteKeys[static_cast<size_t> (i)].offset,
            false,
            false,
            false,
            kWhiteKeys[static_cast<size_t> (i)].keyCode
        });
    }

    // Black-key row: W(1), E(3), [gap], T(6), Y(8), U(10), [gap], O(13), P(15)
    // Positioned above the boundary between adjacent white keys.
    struct BlackSpec
    {
        const char* label;
        int offset;
        int keyCode;
        float afterWhiteIndex;
    };
    constexpr std::array<BlackSpec, 7> kBlackKeys { {
        { "W", 1, 'W', 0.5f },
        { "E", 3, 'E', 1.5f },
        { "T", 6, 'T', 3.5f },
        { "Y", 8, 'Y', 4.5f },
        { "U", 10, 'U', 5.5f },
        { "O", 13, 'O', 7.5f },
        { "P", 15, 'P', 8.5f }
    } };

    const float blackW = whiteW * 0.88f;
    for (const auto& bk : kBlackKeys)
    {
        const float centerX = keysLeft + bk.afterWhiteIndex * (whiteW + gap) + whiteW * 0.5f;
        keyCaps.push_back ({
            { centerX - blackW * 0.5f, topY, blackW, rowHeight },
            bk.label,
            bk.offset,
            true,
            false,
            false,
            bk.keyCode
        });
    }
}

int QwertyKeyboardView::noteForOffset (int semitoneOffset) const noexcept
{
    return (baseOctave + 1) * 12 + semitoneOffset;
}

int QwertyKeyboardView::offsetForKeyCode (int keyCode) const noexcept
{
    switch (keyCode)
    {
        case 'A': return 0;
        case 'W': return 1;
        case 'S': return 2;
        case 'E': return 3;
        case 'D': return 4;
        case 'F': return 5;
        case 'T': return 6;
        case 'G': return 7;
        case 'Y': return 8;
        case 'H': return 9;
        case 'U': return 10;
        case 'J': return 11;
        case 'K': return 12;
        case 'O': return 13;
        case 'L': return 14;
        case 'P': return 15;
        case ';': return 16;
        default:  return -1;
    }
}

juce::String QwertyKeyboardView::noteName (int midiNote)
{
    static constexpr const char* kNames[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    const int pc = ((midiNote % 12) + 12) % 12;
    const int oct = (midiNote / 12) - 1;
    return juce::String (kNames[pc]) + juce::String (oct);
}

const Chop* QwertyKeyboardView::findChopForNote (int midiNote) const noexcept
{
    for (const auto& chop : chops)
    {
        if (chop.assignedNote == midiNote)
            return &chop;
    }
    return nullptr;
}

int QwertyKeyboardView::hitTestKeyCap (juce::Point<float> pos) const noexcept
{
    for (int i = 0; i < static_cast<int> (keyCaps.size()); ++i)
    {
        if (keyCaps[static_cast<size_t> (i)].bounds.contains (pos))
            return i;
    }
    return -1;
}

void QwertyKeyboardView::releaseMouseNote()
{
    if (mouseHeldNote < 0)
        return;

    const int note = mouseHeldNote;
    mouseHeldNote = -1;
    activeNotes.erase (note);
    repaint();
    if (onNoteOff)
        onNoteOff (note);
}

void QwertyKeyboardView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // Panel background & border
    g.setColour (kPanelBg);
    g.fillRoundedRectangle (bounds.reduced (0.5f), 6.0f);
    g.setColour (armed ? kArmedAccent.withAlpha (0.7f) : kPanelBorder);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

    const auto accent = armed ? kArmedAccent : kActiveAccent;

    for (const auto& cap : keyCaps)
    {
        const bool isOctaveKey = cap.isOctaveDown || cap.isOctaveUp;
        const int midiNote = isOctaveKey ? -1 : noteForOffset (cap.semitoneOffset);
        const bool isActive = ! isOctaveKey && activeNotes.count (midiNote) > 0;
        const Chop* mappedChop = isOctaveKey ? nullptr : findChopForNote (midiNote);
        const bool isSelected = mappedChop != nullptr && mappedChop->id == selectedChopId;

        juce::Colour fill = kOctCapBg;
        if (! isOctaveKey)
        {
            if (isActive)
                fill = accent;
            else if (cap.isBlack)
                fill = (mappedChop != nullptr) ? kBlackCapMappedBg : kBlackCapBg;
            else
                fill = (mappedChop != nullptr) ? kWhiteCapMappedBg : kWhiteCapBg;
        }

        g.setColour (fill);
        g.fillRoundedRectangle (cap.bounds, 5.0f);

        juce::Colour border = kCapBorder;
        float strokeWidth = 1.0f;
        if (isActive)
        {
            border = accent.brighter (0.25f);
            strokeWidth = 1.5f;
        }
        else if (isSelected && playbackMode == PlaybackMode::Chop)
        {
            border = armed ? kArmedAccent : kActiveAccent;
            strokeWidth = 1.5f;
        }
        else if (mappedChop != nullptr && playbackMode == PlaybackMode::Chop)
        {
            border = (armed ? kArmedAccent : kActiveAccent).withAlpha (0.55f);
        }

        g.setColour (border);
        g.drawRoundedRectangle (cap.bounds.reduced (0.5f), 5.0f, strokeWidth);

        if (isOctaveKey)
        {
            g.setColour (kTextPrimary);
            g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
            g.drawText (cap.label,
                        cap.bounds.withTrimmedBottom (cap.bounds.getHeight() * 0.4f),
                        juce::Justification::centred);

            g.setColour (kTextMuted);
            g.setFont (juce::Font (juce::FontOptions (9.5f)));
            g.drawText (cap.isOctaveDown ? "-OCT" : "+OCT",
                        cap.bounds.withTrimmedTop (cap.bounds.getHeight() * 0.45f),
                        juce::Justification::centred);
        }
        else
        {
            const juce::Colour keyTextColour = isActive ? kTextDark : kTextPrimary;
            const juce::Colour noteTextColour = isActive
                ? kTextDark.withAlpha (0.85f)
                : (mappedChop != nullptr ? (armed ? kArmedAccent : kActiveAccent) : kTextMuted);

            g.setColour (keyTextColour);
            g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
            g.drawText (cap.label,
                        cap.bounds.withTrimmedBottom (cap.bounds.getHeight() * 0.42f),
                        juce::Justification::centred);

            g.setColour (noteTextColour);
            g.setFont (juce::Font (juce::FontOptions (9.5f)));
            g.drawText (noteName (midiNote),
                        cap.bounds.withTrimmedTop (cap.bounds.getHeight() * 0.48f),
                        juce::Justification::centred);
        }
    }

    // Right-side status hint
    const auto area = getLocalBounds().toFloat().reduced (10.0f);
    const float statusWidth = std::clamp (area.getWidth() * 0.19f, 110.0f, 165.0f);
    const juce::Rectangle<float> statusArea (area.getRight() - statusWidth,
                                             area.getY(),
                                             statusWidth,
                                             area.getHeight());

    g.setColour (armed ? kArmedAccent : kTextMuted);
    g.setFont (juce::Font (juce::FontOptions (10.0f, armed ? juce::Font::bold : juce::Font::plain)));
    const juce::String hint = armed
        ? "ARMED:\nTAP ANY KEY\nTO DROP OR\nOVERWRITE CHOP\nAT PLAYHEAD"
        : "PIANO-ROW\nTYPING INPUT";
    g.drawFittedText (hint, statusArea.toNearestInt(), juce::Justification::centredLeft, 5);
}

void QwertyKeyboardView::resized()
{
    rebuildLayout();
}

void QwertyKeyboardView::mouseDown (const juce::MouseEvent& e)
{
    const int idx = hitTestKeyCap (e.position);
    if (idx < 0)
        return;

    const auto& cap = keyCaps[static_cast<size_t> (idx)];
    if (cap.isOctaveDown)
    {
        setBaseOctave (baseOctave - 1);
        return;
    }
    if (cap.isOctaveUp)
    {
        setBaseOctave (baseOctave + 1);
        return;
    }

    releaseMouseNote();
    const int midiNote = noteForOffset (cap.semitoneOffset);
    if (midiNote >= 0 && midiNote <= 127)
    {
        mouseHeldNote = midiNote;
        activeNotes.insert (midiNote);
        repaint();
        if (onNoteOn)
            onNoteOn (midiNote);
    }
}

void QwertyKeyboardView::mouseUp (const juce::MouseEvent&)
{
    releaseMouseNote();
}

void QwertyKeyboardView::mouseExit (const juce::MouseEvent&)
{
    releaseMouseNote();
}
