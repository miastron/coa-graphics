#pragma once

#include "engine_lights.h"
#include "log.h"

#include <cstdint>

constexpr float kLocalLightFadeSeconds = 1.0f;
constexpr float kSpellLightFadeSeconds = 0.15f;
constexpr float kSpellLightFadeInSeconds = 0.05f;
constexpr float kLocalLightPrioritySmoothingSeconds = 0.3f;
constexpr double kLocalLightSwapMargin = 1.5;
constexpr uint32_t kLocalLightSwapCaptures = 3;
constexpr uint32_t kLocalLightHoldCaptures = 8;
constexpr float kLocalLightIdentityYards = 2.0f;
constexpr float kLocalLightIdentitySpeed = 40.0f;
constexpr float kSpellLightIdentitySpeed = 150.0f;
constexpr float kLocalLightViewExitYards = 5.0f;
constexpr double kLocalLightResetSeconds = 1.0;
constexpr double kLocalLightActivityLogSeconds = 60.0;
constexpr unsigned kSpellLightLogLinesPerWindow = 20;
constexpr double kSpellLightLogWindowSeconds = 1.0;
constexpr uint32_t kLocalLightEntries = kLocalLightCandidatePool + kMaxLocalPointLights;

struct LocalLightActivity
{
    uint32_t admissions = 0;
    uint32_t evictions = 0;
    uint32_t fadeOuts = 0;
    uint32_t heldCaptures = 0;
};

class LocalLightStabiliser
{
public:
    void Step(const LocalLightCamera& camera, int mapId, uint32_t frame, double seconds, LocalLightInputs& lights);
    void Reset();
    const LocalLightActivity& Activity() const { return m_activity; }

private:
    struct Entry
    {
        LocalPointLight light;
        double priority = 0.0;
        double smoothedPriority = 0.0;
        float weight = 0.0f;
        uint32_t challengeCaptures = 0;
        uint32_t absentCaptures = 0;
        bool slotted = false;
        bool evicted = false;
        bool heirToEvictedSlot = false;
        bool yieldsToSpell = false;
        bool enteredAtViewEdge = false;
        bool present = false;
        bool outOfView = false;
        bool shone = false;
        bool reportedAbsent = false;
        bool holdsYieldedLamp = false;
        uintptr_t yieldedLampId = 0;
        float yieldedLampPosition[3] = {};
        float yieldedLampWeight = 0.0f;
        bool reclaimsSlot = false;
        float reclaimedWeight = 0.0f;
    };

    void Replay(LocalLightInputs& lights) const;
    bool HoldOutput(LocalLightInputs& lights);
    float AdvanceMatchClock(double seconds);
    void MatchCandidates(const LocalLightCamera& camera, const LocalLightInputs& lights, float dt);
    Entry* FindEntry(const LocalPointLight& light, float dt);
    Entry* AddEntry(const LocalPointLight& light, double priority);
    void AdvanceWeights(float dt);
    static bool TakesFreeSlotBefore(const Entry& entry, const Entry& other);
    static bool YieldsSlotBefore(const Entry& entry, const Entry& other);
    void Slot(Entry& entry);
    bool FillFreeSlots();
    static bool DisplacedBefore(const Entry& entry, const Entry& other);
    Entry* LampToDisplace();
    void ReleaseLampHeirsBeyondEvictions();
    bool SeatSpells();
    const Entry* YieldedLamp(const Entry& spell) const;
    void ReturnYieldedLamps(const Entry* released, uint32_t count);
    uint32_t AdoptOrphanedEvictions(Entry& weakestEvicted, uint32_t orphans);
    void CancelEvictionsWithoutHeirs();
    void CallOffLeastFadedEvictions(uint32_t count);
    void ChallengeWeakestSlot();
    void RemoveSpentEntries();
    void WriteOutput(LocalLightInputs& lights);
    void LogActivity(double seconds);
    void LogSpellEvent(const Entry& entry, const char* event, const Entry* displaced = nullptr);

    Entry m_entries[kLocalLightEntries] = {};
    uint32_t m_count = 0;
    LocalPointLight m_held[kMaxLocalPointLights] = {};
    uint32_t m_heldCount = 0;
    uint32_t m_rejectedCaptures = 0;
    uint32_t m_orphanCaptures = 0;
    bool m_sceneStarting = true;
    int m_mapId = 0;
    uint32_t m_lastFrame = 0;
    double m_lastSeconds = 0.0;
    double m_lastMatchSeconds = 0.0;
    bool m_matched = false;
    double m_lastLogSeconds = 0.0;
    bool m_started = false;
    LocalLightActivity m_activity;
    LocalLightActivity m_loggedActivity;
    LogLineBudget m_spellLog{kSpellLightLogLinesPerWindow, kSpellLightLogWindowSeconds};
};
