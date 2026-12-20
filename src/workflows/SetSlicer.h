#pragma once

#include "model/SessionTypes.h"

#include <vector>

struct SetSlicer
{
    static std::vector<Chop> sliceByBeats (int totalSampleLength,
                                           double sampleRate,
                                           double bpm,
                                           double beatsPerSlice,
                                           int startSampleOffset = 0,
                                           int rootMidiNote = 36);

    static std::vector<Chop> sliceEqual (int totalSampleLength,
                                         int regionStartSample,
                                         int regionEndSample,
                                         int numSlices,
                                         int rootMidiNote = 36);
};
