#pragma once

namespace cpu_timing_checks
{
constexpr float kToleranceMs = 0.001f;
constexpr DWORD kSleepMs = 5;
constexpr float kLeastMeasuredMs = 1.0f;

int64_t TicksOf(const CpuProfile& profile, float milliseconds)
{
    return static_cast<int64_t>(milliseconds * 0.001 * static_cast<double>(profile.TicksPerSecond()));
}

void AddCalls(CpuProfile& profile, CpuSpan span, unsigned calls, float milliseconds)
{
    for (unsigned i = 0; i < calls; ++i)
        profile.Add(span, TicksOf(profile, milliseconds));
}

void CheckFrameSumsAndMedian()
{
    CpuProfile profile;
    AddCalls(profile, CpuSpan::TreeSway, 3, 2.0f);
    profile.EndFrame();
    AddCalls(profile, CpuSpan::TreeSway, 1, 1.0f);
    profile.EndFrame();
    profile.EndFrame();
    AddCalls(profile, CpuSpan::TreeSway, 2, 4.0f);
    profile.EndFrame();
    const CpuTime sway = profile.TakeInterval(CpuSpan::TreeSway);
    Check(sway.frames == 3 && std::fabs(sway.medianMs - 6.0f) < kToleranceMs &&
              std::fabs(sway.callsPerFrame - 2.0f) < kToleranceMs,
          "a span's frame sample is the sum of its calls that frame, frames without a call are left out, and the "
          "interval reports the median of the sums and the mean calls per frame");
    const CpuTime again = profile.TakeInterval(CpuSpan::TreeSway);
    const CpuTime other = profile.TakeInterval(CpuSpan::LightWalk);
    Check(again.frames == 0 && other.frames == 0,
          "taking an interval empties it, and a span nothing timed has no frames");
}

void CheckScopesFollowTheProfileSwitch()
{
    CpuProfile& profile = GlobalCpuProfile();
    const bool saved = profile.Enabled();
    profile.TakeInterval(CpuSpan::LightWalk);
    profile.Enable(false);
    {
        const CpuScope off(CpuSpan::LightWalk);
        Sleep(kSleepMs);
    }
    profile.EndFrame();
    const CpuTime whileOff = profile.TakeInterval(CpuSpan::LightWalk);
    profile.Enable(true);
    {
        const CpuScope on(CpuSpan::LightWalk);
        Sleep(kSleepMs);
    }
    profile.EndFrame();
    const CpuTime whileOn = profile.TakeInterval(CpuSpan::LightWalk);
    profile.Enable(saved);
    Check(whileOff.frames == 0, "a scope costs nothing and records nothing while the profile is off");
    Check(whileOn.frames == 1 && whileOn.medianMs >= kLeastMeasuredMs && whileOn.callsPerFrame == 1.0f,
          "a scope measures the time between its construction and its end while the profile is on");
}

void CheckLogLine()
{
    CpuProfile profile;
    AddCalls(profile, CpuSpan::TreeSway, 3, 0.5f);
    AddCalls(profile, CpuSpan::GrassCopyDraws, 2, 1.0f);
    profile.EndFrame();
    char text[256] = {};
    DescribeCpuTimes(profile, text, sizeof(text));
    Check(std::strstr(text, "tree sway 1.500 x3") && std::strstr(text, "grass copy draws 2.000 x2") &&
              !std::strstr(text, "unit walk"),
          "the log line names each span that ran with its median in ms and its calls per frame, and omits the rest");
    char tight[24] = {};
    DescribeCpuTimes(profile, tight, sizeof(tight));
    Check(std::strlen(tight) < sizeof(tight), "the log line stays inside a short buffer");
}

void CheckCpuTiming()
{
    CheckFrameSumsAndMedian();
    CheckScopesFollowTheProfileSwitch();
    CheckLogLine();
}
}
