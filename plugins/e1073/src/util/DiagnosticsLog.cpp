#include "util/DiagnosticsLog.h"

namespace e1073
{
    DiagnosticsLog& DiagnosticsLog::instance()
    {
        static DiagnosticsLog singleton;
        return singleton;
    }

    DiagnosticsLog::DiagnosticsLog()
    {
        const auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                             .getChildFile("E1073");
        dir.createDirectory();
        logFile = dir.getChildFile("diagnostics.log");

        if (logFile.existsAsFile() && logFile.getSize() > kMaxFileBytes)
            logFile.deleteFile();

        appendLine("--- E1073 SESSION START " + juce::Time::getCurrentTime().toISO8601(true) + " ---");
    }

    const char* DiagnosticsLog::categoryTag(LogCategory cat) noexcept
    {
        switch (cat)
        {
            case LogCategory::System: return "SYS";
            case LogCategory::Ui:     return "UI";
            case LogCategory::Audio:  return "AUD";
            case LogCategory::Bus:    return "BUS";
        }
        return "LOG";
    }

    void DiagnosticsLog::log(LogCategory category, const juce::String& message)
    {
        const auto ts = juce::Time::getCurrentTime().formatted("%H:%M:%S");
        appendLine("[" + ts + "] [" + categoryTag(category) + "] " + message);
    }

    void DiagnosticsLog::pushTelemetry(const AudioTelemetry& src) noexcept
    {
        const size_t w = writeIdx.load(std::memory_order_relaxed);
        const size_t next = (w + 1) % kRingSize;
        if (next == readIdx.load(std::memory_order_acquire))
            return;

        auto& ev = ring[w];
        ev = src;
        ev.seq = seqCounter.fetch_add(1, std::memory_order_relaxed);
        writeIdx.store(next, std::memory_order_release);
    }

    void DiagnosticsLog::flushTelemetry()
    {
        const auto ts = juce::Time::getCurrentTime().formatted("%H:%M:%S");
        size_t r = readIdx.load(std::memory_order_relaxed);
        const size_t w = writeIdx.load(std::memory_order_acquire);

        while (r != w)
        {
            const auto ev = ring[r];
            r = (r + 1) % kRingSize;
            readIdx.store(r, std::memory_order_release);

            const bool bypass = (ev.flags & 1u) != 0;
            const bool eqOn   = (ev.flags & 2u) != 0;
            const bool mic    = (ev.flags & 4u) != 0;
            const bool pad    = (ev.flags & 8u) != 0;

            appendLine("[" + ts + "] [AUD] #" + juce::String(ev.seq)
                       + " ch=" + juce::String(ev.numCh)
                       + " n=" + juce::String(ev.numSamples)
                       + " in=" + juce::String(ev.inPeak, 4)
                       + " out=" + juce::String(ev.outPeak, 4)
                       + " gain=" + juce::String(ev.gainDb, 1)
                       + " trim=" + juce::String(ev.outDb, 1)
                       + " mode=" + (mic ? "MIC" : "LINE")
                       + " eq=" + (eqOn ? "ON" : "OFF")
                       + " pad=" + (pad ? "ON" : "OFF")
                       + " bypass=" + (bypass ? "ON" : "OFF"));
        }
    }

    void DiagnosticsLog::appendLine(const juce::String& line)
    {
        const juce::ScopedLock sl(fileLock);
        if (logFile.getFullPathName().isEmpty())
            return;

        if (logFile.existsAsFile() && logFile.getSize() > kMaxFileBytes)
        {
            const auto prev = logFile.withFileExtension(".log.old");
            prev.deleteFile();
            logFile.moveFileTo(prev);
        }

        logFile.appendText(line + "\n");
    }
}
