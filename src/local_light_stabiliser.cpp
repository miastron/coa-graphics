#include "local_light_stabiliser.h"

#include "log.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
double SquaredDistance(const LocalPointLight& a, const LocalPointLight& b)
{
    double distanceSquared = 0.0;
    for (int i = 0; i < 3; ++i)
    {
        const double delta = static_cast<double>(a.position[i]) - b.position[i];
        distanceSquared += delta * delta;
    }
    return distanceSquared;
}

double Smoothed(double previous, double current, float dt)
{
    const double alpha = 1.0 - std::exp(-static_cast<double>(dt) / kLocalLightPrioritySmoothingSeconds);
    return previous + (current - previous) * alpha;
}

bool CentreInView(const LocalPointLight& light, const LocalLightCamera& camera)
{
    return PointLightMeetsView(light, camera, -light.cutoff);
}

float EasedFade(float weight)
{
    return weight * weight * (3.0f - 2.0f * weight);
}

float PeakUploaded(const LocalPointLight& light)
{
    return std::max({light.uploadedColor[0], light.uploadedColor[1], light.uploadedColor[2]});
}

bool StructuralFailure(const LocalLightInputs& lights)
{
    return lights.candidateCount == 0 && (lights.capture == LocalLightCapture::DamagedTable ||
                                          lights.capture == LocalLightCapture::TableChanged ||
                                          lights.capture == LocalLightCapture::ReadFault);
}

bool PersistentFailure(const LocalLightInputs& lights)
{
    return lights.capture == LocalLightCapture::UnsupportedClient ||
           lights.capture == LocalLightCapture::CameraOutOfRange;
}

bool SameActivity(const LocalLightActivity& a, const LocalLightActivity& b)
{
    return a.admissions == b.admissions && a.evictions == b.evictions && a.fadeOuts == b.fadeOuts &&
           a.heldCaptures == b.heldCaptures;
}
}

LightSeatPolicy LampSeatPolicy()
{
    return LightSeatPolicy{};
}

LightSeatPolicy SpellSeatPolicy(uint32_t spellSlots, bool seatsOverFadingLights)
{
    LightSeatPolicy policy;
    policy.kind = LightSeatKind::Spells;
    policy.seats = std::min(spellSlots, kMaxSpellLights);
    policy.capacity = seatsOverFadingLights ? kMaxSpellLights : policy.seats;
    policy.fadeInSeconds = kSpellLightFadeInSeconds;
    policy.fadeOutSeconds = kSpellLightFadeSeconds;
    policy.identitySpeed = kSpellLightIdentitySpeed;
    policy.swapCaptures = kSpellLightSwapCaptures;
    return policy;
}

void LightSeatSet::Reset()
{
    m_count = 0;
    m_orphanCaptures = 0;
    m_sceneStarting = true;
    m_matched = false;
}

uint32_t LightSeatSet::Step(const LocalLightCamera& camera, const LocalPointLight* candidates, uint32_t candidateCount,
                            uint32_t frame, double seconds, float dt, LocalPointLight* output)
{
    m_frame = frame;
    m_seconds = seconds;
    MatchCandidates(camera, candidates, candidateCount, AdvanceMatchClock(seconds));
    AdvanceWeights(dt);
    RemoveSpentEntries();
    ReleaseSeatsOfLightsAbsentPastTheirBriefMiss();
    ReleaseSeatsBeyondTheSeatCount();
    FillFreeSlots();
    CancelEvictionsWithoutHeirs();
    m_sceneStarting = false;
    ChallengeWeakestSlot();
    LogSpellsWaitingForASeat();
    return WriteOutput(output);
}

double LightSeatSet::PriorityOf(const LocalPointLight& candidate, const LocalLightCamera& camera) const
{
    return m_policy.kind == LightSeatKind::Spells ? candidate.rankPriority
                                                  : engine::LocalLightPriority(candidate, camera.position);
}

double LightSeatSet::IdentityYards(float dt) const
{
    return kLocalLightIdentityYards + static_cast<double>(m_policy.identitySpeed) * dt;
}

bool LightSeatSet::SeatsOverFadingLights() const
{
    return m_policy.capacity > m_policy.seats;
}

float LightSeatSet::AdvanceMatchClock(double seconds)
{
    const double elapsed =
        m_matched ? std::clamp(seconds - m_lastMatchSeconds, 0.0, double{kLocalLightFadeSeconds}) : 0.0;
    m_matched = true;
    m_lastMatchSeconds = seconds;
    return static_cast<float>(elapsed);
}

bool LightSeatSet::TakesFreeSlotBefore(const Entry& entry, const Entry& other)
{
    if (entry.heirToEvictedSlot != other.heirToEvictedSlot)
        return entry.heirToEvictedSlot;
    return entry.smoothedPriority > other.smoothedPriority;
}

LightSeatSet::Entry* LightSeatSet::FindEntry(const LocalPointLight& light, float dt)
{
    const double identityYards = IdentityYards(dt);
    double nearestSquared = identityYards * identityYards;
    Entry* nearest = nullptr;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry& entry = m_entries[i];
        if (entry.light.nativeId != light.nativeId)
            continue;
        const double distanceSquared = SquaredDistance(entry.light, light);
        if (distanceSquared <= nearestSquared && (!nearest || distanceSquared < nearestSquared))
        {
            nearest = &entry;
            nearestSquared = distanceSquared;
        }
    }
    return nearest;
}

LightSeatSet::Entry* LightSeatSet::AddEntry(const LocalPointLight& light, double priority)
{
    if (m_count == kLocalLightEntries)
        return nullptr;
    Entry& entry = m_entries[m_count++];
    entry = Entry{};
    entry.light = light;
    entry.priority = priority;
    entry.smoothedPriority = priority;
    return &entry;
}

void LightSeatSet::MatchCandidates(const LocalLightCamera& camera, const LocalPointLight* candidates, uint32_t count,
                                   float dt)
{
    for (uint32_t i = 0; i < m_count; ++i)
    {
        m_entries[i].present = false;
        m_entries[i].outOfView = false;
        m_entries[i].enteredAtViewEdge = false;
    }
    for (uint32_t i = 0; i < count; ++i)
    {
        const LocalPointLight& candidate = candidates[i];
        const double priority = PriorityOf(candidate, camera);
        const bool inView = PointLightMeetsView(candidate, camera);
        Entry* entry = FindEntry(candidate, dt);
        if (!entry && !inView)
            continue;
        if (!entry)
        {
            entry = AddEntry(candidate, priority);
            if (!entry)
                continue;
            entry->enteredAtViewEdge = !CentreInView(candidate, camera);
        }
        entry->light = candidate;
        entry->priority = priority;
        entry->smoothedPriority = Smoothed(entry->smoothedPriority, priority, dt);
        entry->present = inView;
        entry->outOfView = !inView;
        entry->absentCaptures = 0;
    }
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry& entry = m_entries[i];
        if (!entry.present && !PointLightMeetsView(entry.light, camera, kLocalLightViewExitYards))
            entry.outOfView = true;
        if (entry.slotted && entry.present == entry.reportedAbsent)
        {
            entry.reportedAbsent = !entry.present;
            LogEvent(entry, entry.present ? "captured again" : entry.outOfView ? "outside the view" : "absent");
        }
    }
}

void LightSeatSet::AdvanceWeights(float dt)
{
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry& entry = m_entries[i];
        if (!entry.slotted)
            continue;
        if (entry.outOfView)
        {
            entry.weight = 0.0f;
            continue;
        }
        const bool shining = entry.present && !entry.evicted;
        entry.weight = shining ? std::min(entry.weight + dt / m_policy.fadeInSeconds, 1.0f)
                               : std::max(entry.weight - dt / m_policy.fadeOutSeconds, 0.0f);
    }
}

uint32_t LightSeatSet::SeatedCount() const
{
    uint32_t seated = 0;
    for (uint32_t i = 0; i < m_count; ++i)
        seated += m_entries[i].slotted && !m_entries[i].leaving ? 1 : 0;
    return seated;
}

void LightSeatSet::ReleaseSeatsOfLightsAbsentPastTheirBriefMiss()
{
    if (!SeatsOverFadingLights())
        return;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry& entry = m_entries[i];
        if (!entry.slotted || entry.leaving || entry.present || entry.outOfView ||
            entry.absentCaptures < kLocalLightBriefMissCaptures)
            continue;
        entry.evicted = true;
        entry.leaving = true;
        LogEvent(entry, "absent past its brief miss: seat freed, fading in a spare slot");
    }
}

void LightSeatSet::ReleaseSeatsBeyondTheSeatCount()
{
    for (uint32_t seated = SeatedCount(); seated > m_policy.seats; --seated)
    {
        Entry* weakest = nullptr;
        for (uint32_t i = 0; i < m_count; ++i)
        {
            Entry& entry = m_entries[i];
            if (entry.slotted && !entry.leaving && (!weakest || entry.smoothedPriority < weakest->smoothedPriority))
                weakest = &entry;
        }
        weakest->evicted = true;
        weakest->leaving = true;
        LogEvent(*weakest, "left a seat the set no longer has");
    }
}

void LightSeatSet::FillFreeSlots()
{
    uint32_t slotted = 0;
    for (uint32_t i = 0; i < m_count; ++i)
        slotted += m_entries[i].slotted ? 1 : 0;
    uint32_t seated = SeatedCount();
    while (seated < m_policy.seats && slotted < m_policy.capacity)
    {
        Entry* best = nullptr;
        for (uint32_t i = 0; i < m_count; ++i)
        {
            Entry& entry = m_entries[i];
            if (!entry.slotted && entry.present && (!best || TakesFreeSlotBefore(entry, *best)))
                best = &entry;
        }
        if (!best)
            return;
        Slot(*best);
        LogEvent(*best, "slotted in a free slot");
        ++slotted;
        ++seated;
    }
}

void LightSeatSet::Slot(Entry& entry)
{
    entry.slotted = true;
    entry.evicted = false;
    entry.leaving = false;
    entry.heirToEvictedSlot = false;
    entry.weight = m_sceneStarting || entry.enteredAtViewEdge ? 1.0f : 0.0f;
    entry.challengeCaptures = 0;
    entry.reportedAbsent = false;
    entry.shone = false;
    entry.reportedWaiting = false;
    ++m_activity.admissions;
}

uint32_t LightSeatSet::AdoptOrphanedEvictions(const Entry& weakestEvicted, uint32_t orphans)
{
    uint32_t adopted = 0;
    for (; adopted < orphans; ++adopted)
    {
        Entry* heir = nullptr;
        for (uint32_t i = 0; i < m_count; ++i)
        {
            Entry& entry = m_entries[i];
            if (entry.slotted || !entry.present || entry.heirToEvictedSlot ||
                entry.smoothedPriority <= kLocalLightSwapMargin * weakestEvicted.smoothedPriority)
                continue;
            if (!heir || entry.smoothedPriority > heir->smoothedPriority)
                heir = &entry;
        }
        if (!heir)
            break;
        heir->heirToEvictedSlot = true;
        heir->challengeCaptures = 0;
    }
    return adopted;
}

void LightSeatSet::CancelEvictionsWithoutHeirs()
{
    uint32_t evictions = 0;
    uint32_t waitingHeirs = 0;
    const Entry* weakestEvicted = nullptr;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        const Entry& entry = m_entries[i];
        const bool revocable = entry.slotted && entry.evicted && !entry.leaving;
        evictions += revocable ? 1 : 0;
        waitingHeirs += !entry.slotted && entry.present && entry.heirToEvictedSlot ? 1 : 0;
        if (revocable && (!weakestEvicted || entry.smoothedPriority < weakestEvicted->smoothedPriority))
            weakestEvicted = &entry;
    }
    if (evictions > waitingHeirs)
        waitingHeirs += AdoptOrphanedEvictions(*weakestEvicted, evictions - waitingHeirs);
    if (evictions <= waitingHeirs)
    {
        m_orphanCaptures = 0;
        return;
    }
    if (++m_orphanCaptures < kLocalLightSwapCaptures)
        return;
    m_orphanCaptures = 0;
    CallOffLeastFadedEvictions(evictions - waitingHeirs);
}

void LightSeatSet::CallOffLeastFadedEvictions(uint32_t count)
{
    for (; count > 0; --count)
    {
        Entry* leastFaded = nullptr;
        for (uint32_t i = 0; i < m_count; ++i)
        {
            Entry& entry = m_entries[i];
            if (entry.slotted && entry.evicted && !entry.leaving && (!leastFaded || entry.weight > leastFaded->weight))
                leastFaded = &entry;
        }
        leastFaded->evicted = false;
    }
}

bool LightSeatSet::HeirWouldFindNoSeat(uint32_t slotted, uint32_t vacating, uint32_t waitingHeirs) const
{
    const uint32_t spare = m_policy.capacity > slotted ? m_policy.capacity - slotted : 0;
    return SeatsOverFadingLights() && waitingHeirs >= vacating + spare;
}

void LightSeatSet::ChallengeWeakestSlot()
{
    uint32_t slotted = 0;
    uint32_t vacating = 0;
    uint32_t waitingHeirs = 0;
    Entry* weakest = nullptr;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry& entry = m_entries[i];
        slotted += entry.slotted ? 1 : 0;
        if (entry.leaving)
            continue;
        if (entry.slotted && (entry.evicted || !entry.present))
            ++vacating;
        else if (entry.slotted && (!weakest || entry.smoothedPriority < weakest->smoothedPriority))
            weakest = &entry;
        if (!entry.slotted && entry.present && entry.heirToEvictedSlot)
            ++waitingHeirs;
    }
    if (!weakest || vacating > waitingHeirs || HeirWouldFindNoSeat(slotted, vacating, waitingHeirs))
        return;
    Entry* challenger = nullptr;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry& entry = m_entries[i];
        if (entry.slotted || !entry.present || entry.heirToEvictedSlot)
            continue;
        if (entry.smoothedPriority > kLocalLightSwapMargin * weakest->smoothedPriority)
            ++entry.challengeCaptures;
        else
            entry.challengeCaptures = 0;
        if (entry.challengeCaptures >= m_policy.swapCaptures &&
            (!challenger || entry.smoothedPriority > challenger->smoothedPriority))
            challenger = &entry;
    }
    if (!challenger)
        return;
    challenger->challengeCaptures = 0;
    challenger->heirToEvictedSlot = true;
    Evict(*weakest);
}

void LightSeatSet::Evict(Entry& weakest)
{
    weakest.evicted = true;
    weakest.leaving = SeatsOverFadingLights();
    ++m_activity.evictions;
    LogEvent(weakest, m_policy.kind == LightSeatKind::Spells ? "replaced by a stronger spell light"
                                                             : "evicted by a stronger lamp");
}

void LightSeatSet::RemoveSpentEntries()
{
    uint32_t kept = 0;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry entry = m_entries[i];
        const bool shining = entry.present && !entry.evicted && !entry.outOfView;
        const bool briefMiss = !entry.present && !entry.evicted && !entry.outOfView &&
                               ++entry.absentCaptures < kLocalLightBriefMissCaptures;
        if (entry.slotted && entry.weight <= 0.0f && !shining && !briefMiss)
        {
            if (!entry.outOfView)
                ++m_activity.fadeOuts;
            LogEvent(entry, "removed from its slot");
            entry.slotted = false;
            entry.evicted = false;
            entry.leaving = false;
            entry.challengeCaptures = 0;
        }
        if (entry.slotted || entry.present)
            m_entries[kept++] = entry;
    }
    m_count = kept;
}

bool LightSeatSet::ShownBefore(const Entry& entry, const Entry& other)
{
    if (entry.leaving != other.leaving)
        return other.leaving;
    return entry.smoothedPriority > other.smoothedPriority;
}

uint32_t LightSeatSet::WriteOutput(LocalPointLight* output)
{
    uint32_t order[kLocalLightEntries];
    uint32_t count = 0;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        if (!m_entries[i].slotted)
            continue;
        uint32_t index = count;
        while (index > 0 && m_entries[i].smoothedPriority > m_entries[order[index - 1]].smoothedPriority)
            --index;
        for (uint32_t j = count; j > index; --j)
            order[j] = order[j - 1];
        order[index] = i;
        ++count;
    }
    for (; count > m_policy.capacity; --count)
    {
        uint32_t dropped = 0;
        for (uint32_t i = 1; i < count; ++i)
            if (ShownBefore(m_entries[order[dropped]], m_entries[order[i]]))
                dropped = i;
        std::copy(order + dropped + 1, order + count, order + dropped);
    }
    for (uint32_t i = 0; i < count; ++i)
    {
        Entry& entry = m_entries[order[i]];
        if (!entry.shone && entry.weight > 0.0f)
        {
            entry.shone = true;
            LogEvent(entry, "shining");
        }
        LocalPointLight light = entry.light;
        const float fade = EasedFade(entry.weight);
        for (int channel = 0; channel < 3; ++channel)
            light.uploadedColor[channel] *= fade;
        output[i] = light;
    }
    return count;
}

void LightSeatSet::LogSpellsWaitingForASeat()
{
    if (m_policy.kind != LightSeatKind::Spells || !LogEnabled(LogLevel::Debug))
        return;
    const Entry* weakest = nullptr;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        const Entry& entry = m_entries[i];
        if (entry.slotted && !entry.leaving && (!weakest || entry.smoothedPriority < weakest->smoothedPriority))
            weakest = &entry;
    }
    const uint32_t seated = SeatedCount();
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry& entry = m_entries[i];
        if (entry.slotted || !entry.present || entry.reportedWaiting)
            continue;
        entry.reportedWaiting = true;
        if (m_log.Admit(m_seconds, "spell lights"))
            VF_LOG_DEBUG("spell light %08X, capture %u at %.3f s: waiting for a seat: %u seated, rank %.5f, weakest "
                         "%.5f",
                         static_cast<unsigned>(entry.light.nativeId), m_frame, m_seconds, seated,
                         entry.smoothedPriority, weakest ? weakest->smoothedPriority : 0.0);
    }
}

void LightSeatSet::LogEvent(const Entry& entry, const char* event)
{
    const bool spells = m_policy.kind == LightSeatKind::Spells;
    if (!LogEnabled(LogLevel::Debug) || !m_log.Admit(m_seconds, spells ? "spell lights" : "lamp slots"))
        return;
    if (spells)
        VF_LOG_DEBUG("spell light %08X, capture %u at %.3f s: %s, rank %.5f at the character, uploaded peak %.4f, "
                     "reach %.1f yd, weight %.2f",
                     static_cast<unsigned>(entry.light.nativeId), m_frame, m_seconds, event, entry.smoothedPriority,
                     PeakUploaded(entry.light), entry.light.cutoff, entry.weight);
    else
        VF_LOG_DEBUG("lamp %08X, capture %u at %.3f s: %s, priority %.5f, uploaded peak %.4f, reach %.1f yd, "
                     "weight %.2f",
                     static_cast<unsigned>(entry.light.nativeId), m_frame, m_seconds, event, entry.smoothedPriority,
                     PeakUploaded(entry.light), entry.light.cutoff, entry.weight);
}

void LocalLightStabiliser::Reset()
{
    m_lamps.Reset();
    m_spells.Reset();
    m_heldCount = 0;
    m_rejectedCaptures = 0;
}

void LocalLightStabiliser::Step(const LocalLightCamera& camera, int mapId, uint32_t frame, double seconds,
                                LocalLightInputs& lights, uint32_t spellSlots)
{
    if (m_started && frame == m_lastFrame)
    {
        Replay(lights);
        return;
    }
    m_lastFrame = frame;
    const bool persistent = PersistentFailure(lights);
    if (persistent || !m_started || mapId != m_mapId || seconds < m_lastSeconds ||
        seconds - m_lastSeconds > kLocalLightResetSeconds)
        Reset();
    const double elapsed = m_started ? std::clamp(seconds - m_lastSeconds, 0.0, double{kLocalLightFadeSeconds}) : 0.0;
    const float dt = static_cast<float>(elapsed);
    if (!m_started)
        m_lastLogSeconds = seconds;
    m_started = true;
    m_mapId = mapId;
    m_lastSeconds = seconds;
    if (persistent)
    {
        lights.pointLightCount = 0;
        lights.spellLightCount = 0;
        m_heldCount = 0;
        StoreOutput(lights);
        return;
    }
    const bool held = HoldOutput(lights);
    const uint32_t lamps = held ? m_heldCount : StepLamps(camera, seconds, dt, lights);
    StepSpells(camera, seconds, dt, spellSlots, lamps, lights);
    StoreOutput(lights);
    if (!held)
        LogActivity(seconds);
}

void LocalLightStabiliser::Replay(LocalLightInputs& lights) const
{
    std::memcpy(lights.pointLights, m_output, sizeof(m_output));
    lights.pointLightCount = m_outputCount;
    lights.spellLightCount = m_outputSpells;
}

void LocalLightStabiliser::ReplayLamps(LocalLightInputs& lights) const
{
    std::memcpy(lights.pointLights, m_held, sizeof(m_held));
    lights.pointLightCount = m_heldCount;
}

bool LocalLightStabiliser::HoldOutput(LocalLightInputs& lights)
{
    if (!StructuralFailure(lights))
    {
        m_rejectedCaptures = 0;
        return false;
    }
    if (m_rejectedCaptures >= kLocalLightHoldCaptures)
        return false;
    ++m_rejectedCaptures;
    ++m_lamps.Activity().heldCaptures;
    ReplayLamps(lights);
    return true;
}

uint32_t LocalLightStabiliser::StepLamps(const LocalLightCamera& camera, double seconds, float dt,
                                         LocalLightInputs& lights)
{
    const uint32_t candidates = std::min(lights.candidateCount, kLocalLightCandidatePool);
    const uint32_t count =
        m_lamps.Step(camera, lights.candidates, candidates, m_lastFrame, seconds, dt, lights.pointLights);
    lights.pointLightCount = count;
    std::memcpy(m_held, lights.pointLights, sizeof(m_held));
    m_heldCount = count;
    return count;
}

void LocalLightStabiliser::StepSpells(const LocalLightCamera& camera, double seconds, float dt, uint32_t spellSlots,
                                      uint32_t lamps, LocalLightInputs& lights)
{
    m_spells.SetPolicy(SpellSeatPolicy(spellSlots, m_spellsSeatOverFadingLights));
    const uint32_t candidates = std::min(lights.spellCandidateCount, kSpellLightCandidatePool);
    const uint32_t spells = m_spells.Step(camera, lights.spellCandidates, candidates, m_lastFrame, seconds, dt,
                                          lights.pointLights + lamps);
    lights.pointLightCount = lamps + spells;
    lights.spellLightCount = spells;
}

void LocalLightStabiliser::StoreOutput(const LocalLightInputs& lights)
{
    std::memcpy(m_output, lights.pointLights, sizeof(m_output));
    m_outputCount = lights.pointLightCount;
    m_outputSpells = lights.spellLightCount;
}

void LocalLightStabiliser::LogActivity(double seconds)
{
    if (seconds - m_lastLogSeconds < kLocalLightActivityLogSeconds)
        return;
    m_lastLogSeconds = seconds;
    const LocalLightActivity& now = m_lamps.Activity();
    const LocalLightActivity& then = m_loggedActivity;
    if (!SameActivity(now, then))
        VF_LOG_DEBUG("local lights: %u admitted, %u evicted, %u faded out, %u captures held since the last line",
                     now.admissions - then.admissions, now.evictions - then.evictions, now.fadeOuts - then.fadeOuts,
                     now.heldCaptures - then.heldCaptures);
    m_loggedActivity = now;
    const LocalLightActivity& spellsNow = m_spells.Activity();
    const LocalLightActivity& spellsThen = m_loggedSpellActivity;
    if (!SameActivity(spellsNow, spellsThen))
        VF_LOG_DEBUG("spell lights: %u seated, %u replaced by a stronger one, %u faded out since the last line",
                     spellsNow.admissions - spellsThen.admissions, spellsNow.evictions - spellsThen.evictions,
                     spellsNow.fadeOuts - spellsThen.fadeOuts);
    m_loggedSpellActivity = spellsNow;
}
