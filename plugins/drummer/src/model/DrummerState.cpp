#include "model/DrummerState.h"

#include <algorithm>
#include <utility>

DrummerState::DrummerState()
{
    for (int i = 0; i < kNumDrumPads; ++i)
    {
        auto& pad = drumPads[static_cast<size_t> (i)];
        pad.slotIndex = i;
        pad.assignedNote = 36 + i; // C2..D#3 default chromatic mapping
    }
    publishAudioSnapshot();
}

const DrumPad* DrummerState::getDrumPad (int slotIndex) const noexcept
{
    if (slotIndex < 0 || slotIndex >= kNumDrumPads)
        return nullptr;
    return &drumPads[static_cast<size_t> (slotIndex)];
}

const DrumPad* DrummerState::findDrumPadByNote (int midiNote) const noexcept
{
    for (const auto& pad : drumPads)
    {
        if (pad.assignedNote == midiNote)
            return &pad;
    }
    return nullptr;
}

void DrummerState::selectDrumPad (int slotIndex)
{
    slotIndex = juce::jlimit (0, kNumDrumPads - 1, slotIndex);
    if (selectedDrumPad == slotIndex)
        return;

    selectedDrumPad = slotIndex;
    publishAudioSnapshot();
    notify();
}

void DrummerState::setDrumPadAsset (int slotIndex, std::shared_ptr<const SampleAsset> asset)
{
    if (slotIndex < 0 || slotIndex >= kNumDrumPads)
        return;

    auto& pad = drumPads[static_cast<size_t> (slotIndex)];
    pad.asset = std::move (asset);
    if (pad.asset != nullptr)
    {
        pad.filePath = pad.asset->file.getFullPathName().toStdString();
        if (pad.name.empty())
            pad.name = pad.asset->displayName.toStdString();
    }
    publishAudioSnapshot();
    notify();
}

void DrummerState::updateDrumPad (int slotIndex, const DrumPad& updated)
{
    if (slotIndex < 0 || slotIndex >= kNumDrumPads)
        return;

    auto& pad = drumPads[static_cast<size_t> (slotIndex)];
    pad = updated;
    pad.slotIndex = slotIndex;
    pad.assignedNote = juce::jlimit (0, 127, pad.assignedNote);
    pad.gainDb = juce::jlimit (-48.0f, 12.0f, pad.gainDb);
    pad.pitchSemitones = juce::jlimit (-24.0f, 24.0f, pad.pitchSemitones);
    publishAudioSnapshot();
    notify();
}

void DrummerState::clearDrumPad (int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= kNumDrumPads)
        return;

    auto& pad = drumPads[static_cast<size_t> (slotIndex)];
    const int keepNote = pad.assignedNote;
    pad = DrumPad {};
    pad.slotIndex = slotIndex;
    pad.assignedNote = keepNote;
    publishAudioSnapshot();
    notify();
}

void DrummerState::swapDrumPads (int slotA, int slotB)
{
    if (slotA < 0 || slotA >= kNumDrumPads || slotB < 0 || slotB >= kNumDrumPads || slotA == slotB)
        return;

    auto& a = drumPads[static_cast<size_t> (slotA)];
    auto& b = drumPads[static_cast<size_t> (slotB)];
    const int noteA = a.assignedNote;
    const int noteB = b.assignedNote;

    std::swap (a, b);
    a.slotIndex = slotA;
    b.slotIndex = slotB;
    a.assignedNote = noteA;
    b.assignedNote = noteB;

    if (selectedDrumPad == slotA)
        selectedDrumPad = slotB;
    else if (selectedDrumPad == slotB)
        selectedDrumPad = slotA;

    publishAudioSnapshot();
    notify();
}

void DrummerState::remapDrumPadToNote (int slotIndex, int newMidiNote)
{
    if (slotIndex < 0 || slotIndex >= kNumDrumPads)
        return;

    newMidiNote = juce::jlimit (0, 127, newMidiNote);
    auto& target = drumPads[static_cast<size_t> (slotIndex)];
    if (target.assignedNote == newMidiNote)
        return;

    const int oldNote = target.assignedNote;
    for (int i = 0; i < kNumDrumPads; ++i)
    {
        if (i != slotIndex && drumPads[static_cast<size_t> (i)].assignedNote == newMidiNote)
        {
            drumPads[static_cast<size_t> (i)].assignedNote = oldNote;
            break;
        }
    }
    target.assignedNote = newMidiNote;
    publishAudioSnapshot();
    notify();
}

void DrummerState::setVelocitySensitive (bool enabled)
{
    if (velocitySensitive == enabled)
        return;

    velocitySensitive = enabled;
    publishAudioSnapshot();
    notify();
}

void DrummerState::setInputViewConfig (const InputViewConfig& config)
{
    inputViewConfig = config;
    notify();
}

void DrummerState::publishAudioSnapshot()
{
    auto snap = std::make_shared<DrummerSnapshot>();
    snap->drumPads = drumPads;
    snap->selectedDrumPad = selectedDrumPad;
    snap->velocitySensitive = velocitySensitive;
    snap->anyDrumSoloed = std::any_of (drumPads.begin(), drumPads.end(),
                                       [] (const DrumPad& p) { return p.soloed; });
    audioSnapshot.store (std::shared_ptr<const DrummerSnapshot> (std::move (snap)), std::memory_order_release);
}

void DrummerState::notify()
{
    if (onStateChanged)
        onStateChanged();
}
