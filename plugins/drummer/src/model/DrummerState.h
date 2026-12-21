#pragma once

#include "model/SessionTypes.h"

#include <juce_core/juce_core.h>

#include <atomic>
#include <functional>
#include <memory>

class DrummerState
{
public:
    DrummerState();

    const std::array<DrumPad, kNumDrumPads>& getDrumPads() const noexcept { return drumPads; }
    const DrumPad* getDrumPad (int slotIndex) const noexcept;
    const DrumPad* findDrumPadByNote (int midiNote) const noexcept;
    int getSelectedDrumPadIndex() const noexcept { return selectedDrumPad; }
    const DrumPad* getSelectedDrumPad() const noexcept { return getDrumPad (selectedDrumPad); }

    void selectDrumPad (int slotIndex);
    void setDrumPadAsset (int slotIndex, std::shared_ptr<const SampleAsset> asset);
    void updateDrumPad (int slotIndex, const DrumPad& updated);
    void clearDrumPad (int slotIndex);
    void swapDrumPads (int slotA, int slotB);
    void remapDrumPadToNote (int slotIndex, int newMidiNote);

    bool isVelocitySensitive() const noexcept { return velocitySensitive; }
    void setVelocitySensitive (bool enabled);

    const InputViewConfig& getInputViewConfig() const noexcept { return inputViewConfig; }
    void setInputViewConfig (const InputViewConfig& config);

    const juce::String& getLastFolder() const noexcept { return lastFolder; }
    void setLastFolder (const juce::String& path) { lastFolder = path; }

    std::shared_ptr<const DrummerSnapshot> getAudioSnapshot() const noexcept
    {
        return audioSnapshot.load (std::memory_order_acquire);
    }

    std::function<void()> onStateChanged;

private:
    void publishAudioSnapshot();
    void notify();

    std::array<DrumPad, kNumDrumPads> drumPads {};
    int selectedDrumPad = 0;
    bool velocitySensitive = true;
    InputViewConfig inputViewConfig;
    juce::String lastFolder;

    std::atomic<std::shared_ptr<const DrummerSnapshot>> audioSnapshot;
};
