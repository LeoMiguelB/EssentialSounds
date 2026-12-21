#pragma once

#include "model/SessionTypes.h"

#include <juce_data_structures/juce_data_structures.h>

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

class SessionState
{
public:
    SessionState();

    // Sample lifecycle
    void setSample (std::shared_ptr<const SampleAsset> newSample);
    std::shared_ptr<const SampleAsset> getSample() const noexcept { return sample; }

    // Chop access & mutations (all undoable)
    const std::vector<Chop>& getChops() const noexcept { return chops; }
    const Chop* findChopById (uint32_t id) const noexcept;
    const Chop* findChopByNote (int midiNote) const noexcept;
    const Chop* getSelectedChop() const noexcept;
    uint32_t getSelectedChopId() const noexcept { return selectedChopId; }
    void selectChop (uint32_t id);

    uint32_t addChop (int startSample, int endSample, int assignedNote);
    void updateChop (const Chop& updated);
    void applyChopSettingsToAll (const Chop& settings);
    void deleteChop (uint32_t id);
    void remapChopToNote (uint32_t id, int newMidiNote);
    void replaceAllChops (std::vector<Chop> newChops, const juce::String& actionName);

    // Warp grid
    const std::vector<WarpMarker>& getWarpMarkers() const noexcept { return warpMarkers; }
    void setWarpMarkers (std::vector<WarpMarker> markers);

    // Global settings
    PlaybackMode getPlaybackMode() const noexcept { return playbackMode; }
    void setPlaybackMode (PlaybackMode mode);

    const StretchSettings& getGlobalStretch() const noexcept { return globalStretch; }
    void setGlobalStretch (const StretchSettings& settings);

    double getSampleBpm() const noexcept { return sampleBpm; }
    void setSampleBpm (double bpm);

    bool isVelocitySensitive() const noexcept { return velocitySensitive; }
    void setVelocitySensitive (bool enabled);

    ChopEndBehavior getGlobalEndBehavior() const noexcept { return globalEndBehavior; }
    void setGlobalEndBehavior (ChopEndBehavior behavior);

    DeclickMode getDeclickMode() const noexcept { return declickMode; }
    void setDeclickMode (DeclickMode mode);

    const juce::String& getBrowserFolder() const noexcept { return browserFolder; }
    void setBrowserFolder (const juce::String& path);

    const InputViewConfig& getInputViewConfig() const noexcept { return inputViewConfig; }
    void setInputViewConfig (const InputViewConfig& config);

    // Undo / Redo
    bool canUndo() const { return undoManager.canUndo(); }
    bool canRedo() const { return undoManager.canRedo(); }
    void undo();
    void redo();

    // Lock-free audio-thread snapshot access
    std::shared_ptr<const AudioSnapshot> getAudioSnapshot() const noexcept
    {
        return audioSnapshot.load (std::memory_order_acquire);
    }

    std::function<void()> onStateChanged;

private:
    class SnapshotUndoAction;

    void applySnapshot (const std::vector<Chop>& newChops, uint32_t newSelectedId);
    void pushUndoableEdit (std::vector<Chop> newChops, uint32_t newSelectedId, const juce::String& name);
    void publishAudioSnapshot();
    void notify();

    juce::UndoManager undoManager;
    std::shared_ptr<const SampleAsset> sample;
    std::vector<Chop> chops;
    std::vector<WarpMarker> warpMarkers;
    uint32_t selectedChopId = 0;
    uint32_t nextChopId = 1;

    PlaybackMode playbackMode = PlaybackMode::Chop;
    StretchSettings globalStretch;
    Chop defaultChopSettings;
    double sampleBpm = 120.0;
    bool velocitySensitive = true;
    ChopEndBehavior globalEndBehavior = ChopEndBehavior::StopAtRegion;
    DeclickMode declickMode = DeclickMode::Soft;
    juce::String browserFolder;
    InputViewConfig inputViewConfig;

    std::atomic<std::shared_ptr<const AudioSnapshot>> audioSnapshot;
};
