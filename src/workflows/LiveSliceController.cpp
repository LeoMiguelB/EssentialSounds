#include "workflows/LiveSliceController.h"

#include <algorithm>
#include <cstdint>

void LiveSliceController::setMode (Mode m) noexcept
{
    if (mode_ != m)
    {
        mode_ = m;
        pendingMarkers_.clear();
    }
}

LiveSliceController::Mode LiveSliceController::getMode() const noexcept
{
    return mode_;
}

void LiveSliceController::reset() noexcept
{
    pendingMarkers_.clear();
}

int LiveSliceController::clampSample (int sample, int totalSampleLength) noexcept
{
    const int safeTotal = std::max (0, totalSampleLength);
    return std::clamp (sample, 0, safeTotal);
}

uint32_t LiveSliceController::allocateNextId (const std::vector<Chop>& chops) noexcept
{
    uint32_t maxId = 0;
    for (const auto& chop : chops)
        maxId = std::max (maxId, chop.id);
    return maxId + 1;
}

std::vector<Chop> LiveSliceController::handleNoteOn (const std::vector<Chop>& currentChops,
                                                     int midiNote,
                                                     int playheadSample,
                                                     int totalSampleLength)
{
    const int safeTotal = std::max (0, totalSampleLength);
    const int clampedPlayhead = clampSample (playheadSample, safeTotal);

    if (mode_ == Mode::HoldToRecord)
    {
        pendingMarkers_[midiNote] = clampedPlayhead;
        return currentChops;
    }

    // TapToStart mode
    std::vector<Chop> updated = currentChops;
    auto it = std::find_if (updated.begin(), updated.end(),
                            [midiNote] (const Chop& c) { return c.assignedNote == midiNote; });

    if (it != updated.end())
    {
        it->startSample = clampedPlayhead;
    }
    else
    {
        Chop chop;
        chop.id = allocateNextId (updated);
        chop.assignedNote = midiNote;
        chop.startSample = clampedPlayhead;
        chop.endSample = safeTotal;
        updated.push_back (std::move (chop));
    }

    std::stable_sort (updated.begin(), updated.end(),
                      [] (const Chop& a, const Chop& b) { return a.startSample < b.startSample; });

    for (size_t i = 0; i < updated.size(); ++i)
    {
        if (i + 1 < updated.size())
            updated[i].endSample = updated[i + 1].startSample;
        else
            updated[i].endSample = safeTotal;
    }

    return updated;
}

std::optional<std::vector<Chop>> LiveSliceController::handleNoteOff (const std::vector<Chop>& currentChops,
                                                                     int midiNote,
                                                                     int playheadSample,
                                                                     int totalSampleLength)
{
    if (mode_ == Mode::TapToStart)
        return std::nullopt;

    const auto markerIt = pendingMarkers_.find (midiNote);
    if (markerIt == pendingMarkers_.end())
        return std::nullopt;

    const int safeTotal = std::max (0, totalSampleLength);
    const int markerStart = clampSample (markerIt->second, safeTotal);
    const int markerEnd = clampSample (playheadSample, safeTotal);
    pendingMarkers_.erase (markerIt);

    int startSample = std::min (markerStart, markerEnd);
    int endSample = std::max (markerStart, markerEnd);

    if (safeTotal > 0 && endSample <= startSample)
    {
        if (startSample < safeTotal)
            endSample = startSample + 1;
        else
            startSample = safeTotal - 1;
    }

    std::vector<Chop> updated = currentChops;
    auto it = std::find_if (updated.begin(), updated.end(),
                            [midiNote] (const Chop& c) { return c.assignedNote == midiNote; });

    if (it != updated.end())
    {
        it->startSample = startSample;
        it->endSample = endSample;
    }
    else
    {
        Chop chop;
        chop.id = allocateNextId (updated);
        chop.assignedNote = midiNote;
        chop.startSample = startSample;
        chop.endSample = endSample;
        updated.push_back (std::move (chop));
    }

    return updated;
}
