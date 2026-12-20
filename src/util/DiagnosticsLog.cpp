#include "util/DiagnosticsLog.h"

DiagnosticsLog& DiagnosticsLog::instance()
{
    static DiagnosticsLog singleton;
    return singleton;
}

DiagnosticsLog::DiagnosticsLog()
{
    const auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                         .getChildFile ("Sampler");
    dir.createDirectory();
    logFile = dir.getChildFile ("diagnostics.log");

    if (logFile.existsAsFile() && logFile.getSize() > kMaxFileBytes)
        logFile.deleteFile();

    appendLine ("--- SESSION START " + juce::Time::getCurrentTime().toISO8601 (true) + " ---");
}

const char* DiagnosticsLog::categoryTag (LogCategory cat) noexcept
{
    switch (cat)
    {
        case LogCategory::System:    return "SYS";
        case LogCategory::Ui:        return "UI";
        case LogCategory::Input:     return "INP";
        case LogCategory::AudioMidi: return "AUD";
        case LogCategory::Transport: return "TRN";
        case LogCategory::ChopState: return "CHP";
    }
    return "LOG";
}

void DiagnosticsLog::log (LogCategory category, const juce::String& message)
{
    const auto ts = juce::Time::getCurrentTime().formatted ("%H:%M:%S");
    appendLine ("[" + ts + "] [" + categoryTag (category) + "] " + message);
}

void DiagnosticsLog::pushAudioEvent (LogCategory category, int32_t a, int32_t b, float f) noexcept
{
    const size_t w = writeIdx.load (std::memory_order_relaxed);
    const size_t next = (w + 1) % kRingSize;
    if (next == readIdx.load (std::memory_order_acquire))
        return; // drop oldest-overflow safely on audio thread

    auto& ev = ring[w];
    ev.seq = seqCounter.fetch_add (1, std::memory_order_relaxed);
    ev.category = category;
    ev.a = a;
    ev.b = b;
    ev.f = f;

    writeIdx.store (next, std::memory_order_release);
}

void DiagnosticsLog::flushAudioEvents()
{
    const auto ts = juce::Time::getCurrentTime().formatted ("%H:%M:%S");
    size_t r = readIdx.load (std::memory_order_relaxed);
    const size_t w = writeIdx.load (std::memory_order_acquire);

    while (r != w)
    {
        const auto ev = ring[r];
        r = (r + 1) % kRingSize;
        readIdx.store (r, std::memory_order_release);

        appendLine ("[" + ts + "] [" + categoryTag (ev.category) + "] #" + juce::String (ev.seq)
                    + " a=" + juce::String (ev.a)
                    + " b=" + juce::String (ev.b)
                    + " f=" + juce::String (ev.f, 2));
    }
}

void DiagnosticsLog::appendLine (const juce::String& line)
{
    const juce::ScopedLock sl (fileLock);
    if (logFile.getFullPathName().isEmpty())
        return;

    if (logFile.existsAsFile() && logFile.getSize() > kMaxFileBytes)
    {
        const auto prev = logFile.withFileExtension (".log.old");
        prev.deleteFile();
        logFile.moveFileTo (prev);
    }

    logFile.appendText (line + "\n");
}
