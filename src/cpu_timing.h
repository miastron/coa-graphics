#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

enum class CpuSpan : unsigned
{
    FrameBegin,
    FrameEnd,
    FogRender,
    TreeSway,
    UnitWalk,
    WaterContacts,
    SpellShadowUnits,
    LightWalk,
    LightTableWalk,
    GrassConstants,
    GrassChunkSetup,
    GrassHooks,
    GrassOriginalDraw,
    GrassCopyDraws,
    Count
};

struct CpuTime
{
    float medianMs = 0.0f;
    float callsPerFrame = 0.0f;
    unsigned frames = 0;
};

class CpuProfile
{
public:
    static constexpr size_t kSpanCount = static_cast<size_t>(CpuSpan::Count);
    static constexpr size_t kMaxFrames = 16384;

    CpuProfile();

    void Enable(bool enabled) { m_enabled.store(enabled, std::memory_order_relaxed); }
    bool Enabled() const { return m_enabled.load(std::memory_order_relaxed); }
    void Add(CpuSpan span, int64_t ticks);
    void EndFrame();
    CpuTime TakeInterval(CpuSpan span);
    int64_t TicksPerSecond() const { return m_ticksPerSecond; }

    static const char* Name(CpuSpan span);

private:
    struct Frame
    {
        std::atomic<int64_t> ticks{0};
        std::atomic<unsigned> calls{0};
    };

    struct History
    {
        std::vector<float> milliseconds;
        uint64_t calls = 0;
    };

    std::atomic<bool> m_enabled{false};
    int64_t m_ticksPerSecond = 1;
    Frame m_frame[kSpanCount];
    History m_history[kSpanCount];
};

CpuProfile& GlobalCpuProfile();
int64_t CpuTicksNow();

inline int64_t CpuSpanBegin()
{
    return GlobalCpuProfile().Enabled() ? CpuTicksNow() : 0;
}

inline void CpuSpanEnd(CpuSpan span, int64_t begin)
{
    if (begin)
        GlobalCpuProfile().Add(span, CpuTicksNow() - begin);
}

class CpuScope
{
public:
    explicit CpuScope(CpuSpan span) : m_span(span), m_start(CpuSpanBegin()) {}
    ~CpuScope() { CpuSpanEnd(m_span, m_start); }
    CpuScope(const CpuScope&) = delete;
    CpuScope& operator=(const CpuScope&) = delete;

private:
    CpuSpan m_span;
    int64_t m_start;
};

void DescribeCpuTimes(CpuProfile& profile, char* text, size_t size);
