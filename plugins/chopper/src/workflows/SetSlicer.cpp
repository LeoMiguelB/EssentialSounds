#include "workflows/SetSlicer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

std::vector<Chop> SetSlicer::sliceByBeats (int totalSampleLength,
                                           double sampleRate,
                                           double bpm,
                                           double beatsPerSlice,
                                           int startSampleOffset,
                                           int rootMidiNote)
{
    if (totalSampleLength <= 0 || sampleRate <= 0.0 || bpm <= 0.0 || beatsPerSlice <= 0.0)
        return {};

    const int start = std::clamp (startSampleOffset, 0, totalSampleLength - 1);
    const double samplesPerBeat = (sampleRate * 60.0) / bpm;
    const double sliceLen = samplesPerBeat * beatsPerSlice;
    if (sliceLen < 1.0)
        return {};

    std::vector<Chop> chops;
    for (int i = 0; i < 128; ++i)
    {
        const int sliceStart = start + static_cast<int> (std::llround (static_cast<double> (i) * sliceLen));
        if (sliceStart >= totalSampleLength)
            break;

        const int sliceEnd = std::min (totalSampleLength,
                                       start + static_cast<int> (std::llround (static_cast<double> (i + 1) * sliceLen)));
        if (sliceEnd <= sliceStart)
            break;

        Chop chop;
        chop.id = 0;
        chop.startSample = sliceStart;
        chop.endSample = sliceEnd;
        chop.assignedNote = std::clamp (rootMidiNote + i, 0, 127);
        chops.push_back (chop);
    }

    return chops;
}

std::vector<Chop> SetSlicer::sliceEqual (int totalSampleLength,
                                         int regionStartSample,
                                         int regionEndSample,
                                         int numSlices,
                                         int rootMidiNote)
{
    if (totalSampleLength <= 0)
        return {};

    const int start = std::clamp (regionStartSample, 0, totalSampleLength);
    const int end = std::clamp (regionEndSample, 0, totalSampleLength);
    if (end <= start)
        return {};

    const int count = std::clamp (numSlices, 1, 128);
    const int64_t regionLength = static_cast<int64_t> (end - start);

    std::vector<Chop> chops;
    chops.reserve (static_cast<size_t> (count));

    for (int i = 0; i < count; ++i)
    {
        const int sliceStart = start + static_cast<int> ((static_cast<int64_t> (i) * regionLength) / count);
        const int sliceEnd = (i == count - 1)
                               ? end
                               : start + static_cast<int> ((static_cast<int64_t> (i + 1) * regionLength) / count);

        Chop chop;
        chop.id = 0;
        chop.startSample = sliceStart;
        chop.endSample = sliceEnd;
        chop.assignedNote = std::clamp (rootMidiNote + i, 0, 127);

        chops.push_back (chop);
    }

    return chops;
}
