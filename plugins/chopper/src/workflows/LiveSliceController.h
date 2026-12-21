#pragma once

#include "model/SessionTypes.h"

#include <optional>
#include <unordered_map>
#include <vector>

class LiveSliceController
{
public:
    enum class Mode
    {
        TapToStart,
        HoldToRecord
    };

    void setMode (Mode m) noexcept;
    Mode getMode() const noexcept;
    void reset() noexcept;

    std::vector<Chop> handleNoteOn (const std::vector<Chop>& currentChops,
                                    int midiNote,
                                    int playheadSample,
                                    int totalSampleLength);

    std::optional<std::vector<Chop>> handleNoteOff (const std::vector<Chop>& currentChops,
                                                    int midiNote,
                                                    int playheadSample,
                                                    int totalSampleLength);

private:
    static int clampSample (int sample, int totalSampleLength) noexcept;
    static uint32_t allocateNextId (const std::vector<Chop>& chops) noexcept;

    Mode mode_ = Mode::TapToStart;
    std::unordered_map<int, int> pendingMarkers_;
};
