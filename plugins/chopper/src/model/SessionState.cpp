#include "model/SessionState.h"

#include <algorithm>
#include <utility>

class SessionState::SnapshotUndoAction final : public juce::UndoableAction
{
public:
    SnapshotUndoAction (SessionState& ownerRef,
                        std::vector<Chop> beforeChops,
                        uint32_t beforeSel,
                        std::vector<Chop> afterChops,
                        uint32_t afterSel)
        : owner (ownerRef),
          oldChops (std::move (beforeChops)),
          oldSelected (beforeSel),
          newChops (std::move (afterChops)),
          newSelected (afterSel)
    {
    }

    bool perform() override
    {
        owner.applySnapshot (newChops, newSelected);
        return true;
    }

    bool undo() override
    {
        owner.applySnapshot (oldChops, oldSelected);
        return true;
    }

    int getSizeInUnits() override { return 1; }

private:
    SessionState& owner;
    std::vector<Chop> oldChops;
    uint32_t oldSelected = 0;
    std::vector<Chop> newChops;
    uint32_t newSelected = 0;
};

SessionState::SessionState()
{
    publishAudioSnapshot();
}

void SessionState::setSample (std::shared_ptr<const SampleAsset> newSample)
{
    sample = std::move (newSample);
    undoManager.clearUndoHistory();
    chops.clear();
    warpMarkers.clear();
    selectedChopId = 0;

    if (sample != nullptr && sample->numSamples() > 0)
    {
        // Seed one full-sample chop on C2 so playback works immediately on load.
        Chop starter;
        starter.id = nextChopId++;
        starter.startSample = 0;
        starter.endSample = sample->numSamples();
        starter.assignedNote = 36; // C2
        chops.push_back (starter);
        selectedChopId = starter.id;
    }

    publishAudioSnapshot();
    notify();
}

const Chop* SessionState::findChopById (uint32_t id) const noexcept
{
    for (const auto& c : chops)
    {
        if (c.id == id)
            return &c;
    }
    return nullptr;
}

const Chop* SessionState::findChopByNote (int midiNote) const noexcept
{
    for (const auto& c : chops)
    {
        if (c.assignedNote == midiNote)
            return &c;
    }
    return nullptr;
}

const Chop* SessionState::getSelectedChop() const noexcept
{
    return findChopById (selectedChopId);
}

void SessionState::selectChop (uint32_t id)
{
    if (selectedChopId == id)
        return;

    selectedChopId = id;
    publishAudioSnapshot();
    notify();
}

uint32_t SessionState::addChop (int startSample, int endSample, int assignedNote)
{
    const int maxSample = (sample != nullptr) ? sample->numSamples() : 0;
    const int clampedStart = juce::jlimit (0, maxSample, startSample);
    const int clampedEnd = juce::jlimit (clampedStart, maxSample, endSample);

    auto updated = chops;
    Chop c = defaultChopSettings;
    c.id = nextChopId++;
    c.startSample = clampedStart;
    c.endSample = (clampedEnd > clampedStart) ? clampedEnd : maxSample;
    c.assignedNote = juce::jlimit (0, 127, assignedNote);
    updated.push_back (c);

    pushUndoableEdit (std::move (updated), c.id, "Add Chop");
    return c.id;
}

void SessionState::updateChop (const Chop& updatedChop)
{
    auto next = chops;
    bool found = false;
    for (auto& c : next)
    {
        if (c.id == updatedChop.id)
        {
            c = updatedChop;
            if (sample != nullptr)
            {
                const int maxSample = sample->numSamples();
                c.startSample = juce::jlimit (0, maxSample, c.startSample);
                c.endSample = juce::jlimit (c.startSample, maxSample, c.endSample);
            }
            found = true;
            break;
        }
    }

    if (! found)
        return;

    pushUndoableEdit (std::move (next), selectedChopId, "Edit Chop");
}

void SessionState::applyChopSettingsToAll (const Chop& settings)
{
    defaultChopSettings.gainDb = settings.gainDb;
    defaultChopSettings.pitchSemitones = settings.pitchSemitones;
    defaultChopSettings.adsr = settings.adsr;
    defaultChopSettings.reverse = settings.reverse;
    defaultChopSettings.playbackBehavior = settings.playbackBehavior;
    defaultChopSettings.voiceMode = settings.voiceMode;

    if (chops.empty())
        return;

    auto next = chops;
    for (auto& c : next)
    {
        c.gainDb = settings.gainDb;
        c.pitchSemitones = settings.pitchSemitones;
        c.adsr = settings.adsr;
        c.reverse = settings.reverse;
        c.playbackBehavior = settings.playbackBehavior;
        c.voiceMode = settings.voiceMode;
    }

    pushUndoableEdit (std::move (next), selectedChopId, "Update All Chops");
}

void SessionState::deleteChop (uint32_t id)
{
    auto next = chops;
    auto it = std::remove_if (next.begin(), next.end(), [id] (const Chop& c) { return c.id == id; });
    if (it == next.end())
        return;

    next.erase (it, next.end());
    uint32_t nextSel = selectedChopId;
    if (selectedChopId == id)
        nextSel = next.empty() ? 0 : next.front().id;

    pushUndoableEdit (std::move (next), nextSel, "Delete Chop");
}

void SessionState::remapChopToNote (uint32_t id, int newMidiNote)
{
    newMidiNote = juce::jlimit (0, 127, newMidiNote);
    auto next = chops;

    auto targetIt = std::find_if (next.begin(), next.end(), [id] (const Chop& c) { return c.id == id; });
    if (targetIt == next.end() || targetIt->assignedNote == newMidiNote)
        return;

    const int oldNote = targetIt->assignedNote;
    auto existingIt = std::find_if (next.begin(), next.end(), [id, newMidiNote] (const Chop& c)
    {
        return c.id != id && c.assignedNote == newMidiNote;
    });

    // Swap notes if target key is already occupied.
    if (existingIt != next.end())
        existingIt->assignedNote = oldNote;

    targetIt->assignedNote = newMidiNote;
    pushUndoableEdit (std::move (next), id, "Remap Chop Key");
}

void SessionState::replaceAllChops (std::vector<Chop> newChops, const juce::String& actionName)
{
    const bool inheritDefaults = (actionName.startsWith ("Set Slicer") || actionName == "Live Slice");
    for (auto& c : newChops)
    {
        if (c.id == 0)
            c.id = nextChopId++;
        else if (c.id >= nextChopId)
            nextChopId = c.id + 1;

        if (inheritDefaults)
        {
            c.gainDb = defaultChopSettings.gainDb;
            c.pitchSemitones = defaultChopSettings.pitchSemitones;
            c.adsr = defaultChopSettings.adsr;
            c.reverse = defaultChopSettings.reverse;
            c.playbackBehavior = defaultChopSettings.playbackBehavior;
            c.voiceMode = defaultChopSettings.voiceMode;
        }
    }

    const uint32_t nextSel = newChops.empty() ? 0 : newChops.front().id;
    pushUndoableEdit (std::move (newChops), nextSel, actionName);
}

void SessionState::setWarpMarkers (std::vector<WarpMarker> markers)
{
    warpMarkers = std::move (markers);
    notify();
}

void SessionState::setPlaybackMode (PlaybackMode mode)
{
    if (playbackMode == mode)
        return;

    playbackMode = mode;
    publishAudioSnapshot();
    notify();
}

void SessionState::setGlobalStretch (const StretchSettings& settings)
{
    globalStretch = settings;
    publishAudioSnapshot();
    notify();
}

void SessionState::setSampleBpm (double bpm)
{
    sampleBpm = juce::jlimit (20.0, 300.0, bpm);
    notify();
}

void SessionState::setVelocitySensitive (bool enabled)
{
    if (velocitySensitive == enabled)
        return;

    velocitySensitive = enabled;
    publishAudioSnapshot();
    notify();
}

void SessionState::setGlobalEndBehavior (ChopEndBehavior behavior)
{
    if (globalEndBehavior == behavior)
        return;

    globalEndBehavior = behavior;
    publishAudioSnapshot();
    notify();
}

void SessionState::setDeclickMode (DeclickMode mode)
{
    if (declickMode == mode)
        return;

    declickMode = mode;
    publishAudioSnapshot();
    notify();
}

void SessionState::setBrowserFolder (const juce::String& path)
{
    browserFolder = path;
}

void SessionState::setInputViewConfig (const InputViewConfig& config)
{
    inputViewConfig = config;
    publishAudioSnapshot();
    notify();
}

void SessionState::undo()
{
    if (undoManager.undo())
        notify();
}

void SessionState::redo()
{
    if (undoManager.redo())
        notify();
}

void SessionState::applySnapshot (const std::vector<Chop>& newChops, uint32_t newSelectedId)
{
    chops = newChops;
    selectedChopId = newSelectedId;
    publishAudioSnapshot();
}

void SessionState::pushUndoableEdit (std::vector<Chop> newChops, uint32_t newSelectedId, const juce::String& name)
{
    undoManager.beginNewTransaction (name);
    undoManager.perform (new SnapshotUndoAction (*this, chops, selectedChopId, std::move (newChops), newSelectedId));
    notify();
}

void SessionState::publishAudioSnapshot()
{
    auto snap = std::make_shared<AudioSnapshot>();
    snap->sample = sample;
    snap->chops = chops;
    snap->playbackMode = playbackMode;
    snap->selectedChopId = selectedChopId;
    snap->keyboardRootNote = juce::jlimit (24, 96, (inputViewConfig.baseOctave + 1) * 12);
    snap->velocitySensitive = velocitySensitive;
    snap->globalEndBehavior = globalEndBehavior;
    snap->declickMode = declickMode;
    snap->globalStretch = globalStretch;

    audioSnapshot.store (std::shared_ptr<const AudioSnapshot> (std::move (snap)), std::memory_order_release);
}

void SessionState::notify()
{
    if (onStateChanged)
        onStateChanged();
}
