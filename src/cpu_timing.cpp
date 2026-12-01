#include "cpu_timing.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>

namespace
{
constexpr float kMillisecondsPerSecond = 1000.0f;

constexpr const char* kSpanNames[] = {"frame begin",     "frame end",          "fog render",   "tree sway",
                                      "unit walk",       "water contacts",     "spell shadow units",
                                      "light walk",      "light table",        "grass constants",
                                      "grass chunks",    "grass hooks",        "grass draw",   "grass copy draws"};
static_assert(sizeof(kSpanNames) / sizeof(kSpanNames[0]) == CpuProfile::kSpanCount,
              "every span has a name in the log line");
}

int64_t CpuTicksNow()
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}

CpuProfile::CpuProfile()
{
    LARGE_INTEGER frequency;
    if (QueryPerformanceFrequency(&frequency) && frequency.QuadPart > 0)
        m_ticksPerSecond = frequency.QuadPart;
}

CpuProfile& GlobalCpuProfile()
{
    static CpuProfile profile;
    return profile;
}

const char* CpuProfile::Name(CpuSpan span)
{
    return kSpanNames[static_cast<size_t>(span)];
}

void CpuProfile::Add(CpuSpan span, int64_t ticks)
{
    Frame& frame = m_frame[static_cast<size_t>(span)];
    frame.ticks.fetch_add(ticks, std::memory_order_relaxed);
    frame.calls.fetch_add(1, std::memory_order_relaxed);
}

void CpuProfile::EndFrame()
{
    for (size_t i = 0; i < kSpanCount; ++i)
    {
        const unsigned calls = m_frame[i].calls.exchange(0, std::memory_order_relaxed);
        const int64_t ticks = m_frame[i].ticks.exchange(0, std::memory_order_relaxed);
        History& history = m_history[i];
        if (calls == 0 || history.milliseconds.size() >= kMaxFrames)
            continue;
        history.milliseconds.push_back(static_cast<float>(ticks) * kMillisecondsPerSecond /
                                       static_cast<float>(m_ticksPerSecond));
        history.calls += calls;
    }
}

CpuTime CpuProfile::TakeInterval(CpuSpan span)
{
    History& history = m_history[static_cast<size_t>(span)];
    CpuTime interval;
    interval.frames = static_cast<unsigned>(history.milliseconds.size());
    if (interval.frames > 0)
    {
        const auto middle = history.milliseconds.begin() + history.milliseconds.size() / 2;
        std::nth_element(history.milliseconds.begin(), middle, history.milliseconds.end());
        interval.medianMs = *middle;
        interval.callsPerFrame = static_cast<float>(history.calls) / static_cast<float>(interval.frames);
    }
    history.milliseconds.clear();
    history.calls = 0;
    return interval;
}

void DescribeCpuTimes(CpuProfile& profile, char* text, size_t size)
{
    if (size == 0)
        return;
    text[0] = 0;
    size_t used = 0;
    for (size_t i = 0; i < CpuProfile::kSpanCount && used + 1 < size; ++i)
    {
        const CpuSpan span = static_cast<CpuSpan>(i);
        const CpuTime interval = profile.TakeInterval(span);
        if (interval.frames == 0)
            continue;
        const char* const separator = used ? ", " : "";
        const int written = std::snprintf(text + used, size - used, "%s%s %.3f x%.0f", separator,
                                          CpuProfile::Name(span), interval.medianMs, interval.callsPerFrame);
        if (written < 0)
            break;
        used = std::min(used + static_cast<size_t>(written), size - 1);
    }
}
