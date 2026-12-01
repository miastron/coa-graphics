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
constexpr uint32_t kSpellLightSwapCaptures = 1;
constexpr uint32_t kLocalLightBriefMissCaptures = 3;
constexpr uint32_t kLocalLightHoldCaptures = 8;
constexpr float kLocalLightIdentityYards = 2.0f;
constexpr float kLocalLightIdentitySpeed = 40.0f;
constexpr float kSpellLightIdentitySpeed = 150.0f;
constexpr float kLocalLightViewExitYards = 5.0f;
constexpr double kLocalLightResetSeconds = 1.0;
constexpr double kLocalLightActivityLogSeconds = 60.0;
constexpr unsigned kSpellLightLogLinesPerWindow = 20;
constexpr unsigned kLampLightLogLinesPerWindow = 20;
constexpr double kSpellLightLogWindowSeconds = 1.0;
constexpr uint32_t kLocalLightEntries = kLocalLightCandidatePool + kMaxLampLights;
constexpr bool kSpellLightsSeatOverFadingLights = true;

struct LocalLightActivity
{
    uint32_t admissions = 0;
    uint32_t evictions = 0;
    uint32_t fadeOuts = 0;
    uint32_t heldCaptures = 0;
};

enum class LightSeatKind : uint32_t
{
    Lamps,
    Spells,
};

struct LightSeatPolicy
{
    LightSeatKind kind = LightSeatKind::Lamps;
    uint32_t seats = kMaxLampLights;
    uint32_t capacity = kMaxLampLights;
    float fadeInSeconds = kLocalLightFadeSeconds;
    float fadeOutSeconds = kLocalLightFadeSeconds;
    float identitySpeed = kLocalLightIdentitySpeed;
    uint32_t swapCaptures = kLocalLightSwapCaptures;
};

LightSeatPolicy LampSeatPolicy();
LightSeatPolicy SpellSeatPolicy(uint32_t spellSlots, bool seatsOverFadingLights);

class LightSeatSet
{
public:
    explicit LightSeatSet(const LightSeatPolicy& policy) : m_policy(policy) {}
    void SetPolicy(const LightSeatPolicy& policy) { m_policy = policy; }
    void Reset();
    uint32_t Step(const LocalLightCamera& camera, const LocalPointLight* candidates, uint32_t candidateCount,
                  uint32_t frame, double seconds, float dt, LocalPointLight* output);
    const LocalLightActivity& Activity() const { return m_activity; }
    LocalLightActivity& Activity() { return m_activity; }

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
        bool leaving = false;
        bool heirToEvictedSlot = false;
        bool enteredAtViewEdge = false;
        bool present = false;
        bool outOfView = false;
        bool shone = false;
        bool reportedAbsent = false;
        bool reportedWaiting = false;
    };

    double PriorityOf(const LocalPointLight& candidate, const LocalLightCamera& camera) const;
    double IdentityYards(float dt) const;
    bool SeatsOverFadingLights() const;
    float AdvanceMatchClock(double seconds);
    void MatchCandidates(const LocalLightCamera& camera, const LocalPointLight* candidates, uint32_t count,
                         float dt);
    Entry* FindEntry(const LocalPointLight& light, float dt);
    Entry* AddEntry(const LocalPointLight& light, double priority);
    void AdvanceWeights(float dt);
    static bool TakesFreeSlotBefore(const Entry& entry, const Entry& other);
    uint32_t SeatedCount() const;
    void Slot(Entry& entry);
    void ReleaseSeatsOfLightsAbsentPastTheirBriefMiss();
    void ReleaseSeatsBeyondTheSeatCount();
    void FillFreeSlots();
    uint32_t AdoptOrphanedEvictions(const Entry& weakestEvicted, uint32_t orphans);
    void CancelEvictionsWithoutHeirs();
    void CallOffLeastFadedEvictions(uint32_t count);
    bool HeirWouldFindNoSeat(uint32_t slotted, uint32_t vacating, uint32_t waitingHeirs) const;
    void ChallengeWeakestSlot();
    void Evict(Entry& weakest);
    void RemoveSpentEntries();
    static bool ShownBefore(const Entry& entry, const Entry& other);
    uint32_t WriteOutput(LocalPointLight* output);
    void LogSpellsWaitingForASeat();
    void LogEvent(const Entry& entry, const char* event);

    LightSeatPolicy m_policy;
    Entry m_entries[kLocalLightEntries] = {};
    uint32_t m_count = 0;
    uint32_t m_orphanCaptures = 0;
    bool m_sceneStarting = true;
    double m_lastMatchSeconds = 0.0;
    bool m_matched = false;
    uint32_t m_frame = 0;
    double m_seconds = 0.0;
    LocalLightActivity m_activity;
    LogLineBudget m_log{kLampLightLogLinesPerWindow, kSpellLightLogWindowSeconds};
};

class LocalLightStabiliser
{
public:
    explicit LocalLightStabiliser(bool spellsSeatOverFadingLights = kSpellLightsSeatOverFadingLights)
        : m_spellsSeatOverFadingLights(spellsSeatOverFadingLights)
    {
    }
    void Step(const LocalLightCamera& camera, int mapId, uint32_t frame, double seconds, LocalLightInputs& lights,
              uint32_t spellSlots = kDefaultSpellLightSlots);
    void Reset();
    const LocalLightActivity& Activity() const { return m_lamps.Activity(); }
    const LocalLightActivity& SpellActivity() const { return m_spells.Activity(); }

private:
    void Replay(LocalLightInputs& lights) const;
    void ReplayLamps(LocalLightInputs& lights) const;
    bool HoldOutput(LocalLightInputs& lights);
    uint32_t StepLamps(const LocalLightCamera& camera, double seconds, float dt, LocalLightInputs& lights);
    void StepSpells(const LocalLightCamera& camera, double seconds, float dt, uint32_t spellSlots, uint32_t lamps,
                    LocalLightInputs& lights);
    void StoreOutput(const LocalLightInputs& lights);
    void LogActivity(double seconds);

    LightSeatSet m_lamps{LampSeatPolicy()};
    LightSeatSet m_spells{SpellSeatPolicy(kDefaultSpellLightSlots, kSpellLightsSeatOverFadingLights)};
    bool m_spellsSeatOverFadingLights = kSpellLightsSeatOverFadingLights;
    LocalPointLight m_held[kMaxLampLights] = {};
    uint32_t m_heldCount = 0;
    LocalPointLight m_output[kMaxUploadedLights] = {};
    uint32_t m_outputCount = 0;
    uint32_t m_outputSpells = 0;
    uint32_t m_rejectedCaptures = 0;
    int m_mapId = 0;
    uint32_t m_lastFrame = 0;
    double m_lastSeconds = 0.0;
    double m_lastLogSeconds = 0.0;
    bool m_started = false;
    LocalLightActivity m_loggedActivity;
    LocalLightActivity m_loggedSpellActivity;
};
