#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <atomic>
#include <cstdint>

enum class LogCategory : uint8_t
{
    System,
    Ui,
    Input,
    AudioMidi,
    Transport,
    ChopState
};

struct AudioLogEvent
{
    uint32_t seq = 0;
    LogCategory category = LogCategory::AudioMidi;
    int32_t a = 0; // e.g. midiNote or playbackMode
    int32_t b = 0; // e.g. chopId or playing flag
    float   f = 0.0f; // e.g. pitchSemitones or velocity
};

class DiagnosticsLog
{
public:
    static DiagnosticsLog& instance();

    // Message-thread logging (writes immediately to rolling log file)
    void log (LogCategory category, const juce::String& message);

    // Real-time-safe audio-thread logging (zero locks, zero heap allocations)
    void pushAudioEvent (LogCategory category, int32_t a, int32_t b, float f = 0.0f) noexcept;

    // Drain any queued audio-thread events onto disk (call from UI timer)
    void flushAudioEvents();

    juce::File getLogFile() const { return logFile; }

private:
    DiagnosticsLog();
    void appendLine (const juce::String& line);
    static const char* categoryTag (LogCategory cat) noexcept;

    static constexpr size_t kRingSize = 256;
    std::array<AudioLogEvent, kRingSize> ring {};
    std::atomic<size_t> writeIdx { 0 };
    std::atomic<size_t> readIdx { 0 };
    std::atomic<uint32_t> seqCounter { 0 };

    juce::CriticalSection fileLock;
    juce::File logFile;
    static constexpr juce::int64 kMaxFileBytes = 2 * 1024 * 1024; // 2 MB cap
};
