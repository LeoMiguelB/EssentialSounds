#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <atomic>
#include <cstdint>

namespace e1073
{
    enum class LogCategory : uint8_t
    {
        System,
        Ui,
        Audio,
        Bus
    };

    struct AudioTelemetry
    {
        uint32_t seq = 0;
        int32_t  numCh = 0;
        int32_t  numSamples = 0;
        float    inPeak = 0.0f;
        float    outPeak = 0.0f;
        float    gainDb = 0.0f;
        float    outDb = 0.0f;
        uint8_t  flags = 0; // bit0=bypass, bit1=eqOn, bit2=mic, bit3=pad
    };

    class DiagnosticsLog
    {
    public:
        static DiagnosticsLog& instance();

        void log(LogCategory category, const juce::String& message);
        void pushTelemetry(const AudioTelemetry& ev) noexcept;
        void flushTelemetry();

        juce::File getLogFile() const { return logFile; }

    private:
        DiagnosticsLog();
        void appendLine(const juce::String& line);
        static const char* categoryTag(LogCategory cat) noexcept;

        static constexpr size_t kRingSize = 64;
        std::array<AudioTelemetry, kRingSize> ring {};
        std::atomic<size_t> writeIdx { 0 };
        std::atomic<size_t> readIdx { 0 };
        std::atomic<uint32_t> seqCounter { 0 };

        juce::CriticalSection fileLock;
        juce::File logFile;
        static constexpr juce::int64 kMaxFileBytes = 2 * 1024 * 1024;
    };
}
