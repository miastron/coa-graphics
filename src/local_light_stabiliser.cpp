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

double IdentityYards(const LocalPointLight& light, float dt)
{
    const float speed = light.source == LocalLightSource::Spell ? kSpellLightIdentitySpeed : kLocalLightIdentitySpeed;
    return kLocalLightIdentityYards + static_cast<double>(speed) * dt;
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

float FadeOutSeconds(const LocalPointLight& light, bool yieldsToSpell)
{
    return light.source == LocalLightSource::Spell || yieldsToSpell ? kSpellLightFadeSeconds : kLocalLightFadeSeconds;
}

float FadeInSeconds(const LocalPointLight& light)
{
    return light.source == LocalLightSource::Spell ? kSpellLightFadeInSeconds : kLocalLightFadeSeconds;
}

float EasedFade(float weight)
{
    return weight * weight * (3.0f - 2.0f * weight);
}

bool StructuralFailure(const LocalLightInputs& lights)
{
    return lights.candidateCount == 0 && (lights.capture == LocalLightCapture::DamagedTable ||
                                          lights.capture == LocalLightCapture::TableChanged ||
                                          lights.capture == LocalLightCapture::ReadFault);
}

bool SourceDecides(const LocalPointLight& a, const LocalPointLight& b)
{
    return engine::OutranksBySource(a, b) || engine::OutranksBySource(b, a);
}

bool IsSpell(const LocalPointLight& light)
{
    return light.source == LocalLightSource::Spell;
}

bool PersistentFailure(const LocalLightInputs& lights)
{
    return lights.capture == LocalLightCapture::UnsupportedClient ||
           lights.capture == LocalLightCapture::CameraOutOfRange;
}
}

void LocalLightStabiliser::Reset()
{
    m_count = 0;
    m_heldCount = 0;
    m_rejectedCaptures = 0;
    m_orphanCaptures = 0;
    m_sceneStarting = true;
    m_matched = false;
}

void LocalLightStabiliser::Step(const LocalLightCamera& camera, int mapId, uint32_t frame, double seconds,
                                LocalLightInputs& lights)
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
        m_heldCount = 0;
        return;
    }
    if (HoldOutput(lights))
        return;
    MatchCandidates(camera, lights, AdvanceMatchClock(seconds));
    AdvanceWeights(dt);
    RemoveSpentEntries();
    const bool spellTookAFreeSlot = FillFreeSlots();
    if (SeatSpells() || spellTookAFreeSlot)
        ReleaseLampHeirsBeyondEvictions();
    CancelEvictionsWithoutHeirs();
    m_sceneStarting = false;
    ChallengeWeakestSlot();
    WriteOutput(lights);
    LogActivity(seconds);
}

void LocalLightStabiliser::Replay(LocalLightInputs& lights) const
{
    std::memcpy(lights.pointLights, m_held, sizeof(m_held));
    lights.pointLightCount = m_heldCount;
}

float LocalLightStabiliser::AdvanceMatchClock(double seconds)
{
    const double elapsed =
        m_matched ? std::clamp(seconds - m_lastMatchSeconds, 0.0, double{kLocalLightFadeSeconds}) : 0.0;
    m_matched = true;
    m_lastMatchSeconds = seconds;
    return static_cast<float>(elapsed);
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
    ++m_activity.heldCaptures;
    Replay(lights);
    return true;
}

bool LocalLightStabiliser::TakesFreeSlotBefore(const Entry& entry, const Entry& other)
{
    if (SourceDecides(entry.light, other.light))
        return engine::OutranksBySource(entry.light, other.light);
    if (entry.reclaimsSlot != other.reclaimsSlot)
        return entry.reclaimsSlot;
    if (entry.heirToEvictedSlot != other.heirToEvictedSlot)
        return entry.heirToEvictedSlot;
    return entry.smoothedPriority > other.smoothedPriority;
}

bool LocalLightStabiliser::YieldsSlotBefore(const Entry& entry, const Entry& other)
{
    if (SourceDecides(entry.light, other.light))
        return engine::OutranksBySource(other.light, entry.light);
    return entry.smoothedPriority < other.smoothedPriority;
}

LocalLightStabiliser::Entry* LocalLightStabiliser::FindEntry(const LocalPointLight& light, float dt)
{
    const double identityYards = IdentityYards(light, dt);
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

LocalLightStabiliser::Entry* LocalLightStabiliser::AddEntry(const LocalPointLight& light, double priority)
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

void LocalLightStabiliser::MatchCandidates(const LocalLightCamera& camera, const LocalLightInputs& lights, float dt)
{
    for (uint32_t i = 0; i < m_count; ++i)
    {
        m_entries[i].present = false;
        m_entries[i].outOfView = false;
        m_entries[i].enteredAtViewEdge = false;
    }
    const uint32_t count = std::min(lights.candidateCount, kLocalLightCandidatePool);
    for (uint32_t i = 0; i < count; ++i)
    {
        const LocalPointLight& candidate = lights.candidates[i];
        const double priority = engine::LocalLightPriority(candidate, camera.position);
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
            LogSpellEvent(*entry, "added");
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
            LogSpellEvent(entry, entry.present ? "captured again" : entry.outOfView ? "outside the view" : "absent");
        }
    }
}

void LocalLightStabiliser::AdvanceWeights(float dt)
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
        entry.weight = shining ? std::min(entry.weight + dt / FadeInSeconds(entry.light), 1.0f)
                               : std::max(entry.weight - dt / FadeOutSeconds(entry.light, entry.yieldsToSpell), 0.0f);
    }
}

bool LocalLightStabiliser::FillFreeSlots()
{
    uint32_t slotted = 0;
    bool spellSlotted = false;
    for (uint32_t i = 0; i < m_count; ++i)
        slotted += m_entries[i].slotted ? 1 : 0;
    while (slotted < kMaxLocalPointLights)
    {
        Entry* best = nullptr;
        for (uint32_t i = 0; i < m_count; ++i)
        {
            Entry& entry = m_entries[i];
            if (!entry.slotted && entry.present && (!best || TakesFreeSlotBefore(entry, *best)))
                best = &entry;
        }
        if (!best)
            break;
        Slot(*best);
        LogSpellEvent(*best, "slotted in a free slot");
        spellSlotted = spellSlotted || IsSpell(best->light);
        ++slotted;
    }
    for (uint32_t i = 0; i < m_count; ++i)
        m_entries[i].reclaimsSlot = false;
    return spellSlotted;
}

void LocalLightStabiliser::Slot(Entry& entry)
{
    entry.slotted = true;
    entry.evicted = false;
    entry.heirToEvictedSlot = false;
    entry.weight = entry.reclaimsSlot ? entry.reclaimedWeight : 0.0f;
    if (m_sceneStarting || entry.enteredAtViewEdge)
        entry.weight = 1.0f;
    entry.challengeCaptures = 0;
    entry.reportedAbsent = false;
    entry.shone = false;
    entry.reclaimsSlot = false;
    entry.holdsYieldedLamp = false;
    ++m_activity.admissions;
}

LocalLightStabiliser::Entry* LocalLightStabiliser::LampToDisplace()
{
    Entry* lamp = nullptr;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry& entry = m_entries[i];
        if (!entry.slotted || IsSpell(entry.light))
            continue;
        if (!lamp || DisplacedBefore(entry, *lamp))
            lamp = &entry;
    }
    return lamp;
}

bool LocalLightStabiliser::DisplacedBefore(const Entry& entry, const Entry& other)
{
    if (entry.evicted != other.evicted)
        return !entry.evicted;
    return entry.smoothedPriority < other.smoothedPriority;
}

void LocalLightStabiliser::ReleaseLampHeirsBeyondEvictions()
{
    uint32_t evictions = 0;
    uint32_t heirs = 0;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        evictions += m_entries[i].slotted && m_entries[i].evicted ? 1 : 0;
        heirs += !m_entries[i].slotted && m_entries[i].heirToEvictedSlot ? 1 : 0;
    }
    for (; heirs > evictions; --heirs)
    {
        Entry* weakest = nullptr;
        for (uint32_t i = 0; i < m_count; ++i)
        {
            Entry& entry = m_entries[i];
            if (!entry.slotted && entry.heirToEvictedSlot && !IsSpell(entry.light) &&
                (!weakest || entry.smoothedPriority < weakest->smoothedPriority))
                weakest = &entry;
        }
        if (!weakest)
            return;
        weakest->heirToEvictedSlot = false;
        weakest->challengeCaptures = 0;
    }
}

bool LocalLightStabiliser::SeatSpells()
{
    bool seated = false;
    for (;;)
    {
        Entry* spell = nullptr;
        for (uint32_t i = 0; i < m_count; ++i)
        {
            Entry& entry = m_entries[i];
            if (!entry.slotted && entry.present && IsSpell(entry.light) &&
                (!spell || entry.smoothedPriority > spell->smoothedPriority))
                spell = &entry;
        }
        Entry* lamp = spell ? LampToDisplace() : nullptr;
        if (!lamp)
            return seated;
        LogSpellEvent(*spell, "slotted", lamp);
        Slot(*spell);
        if (spell->weight <= 0.0f)
        {
            spell->holdsYieldedLamp = true;
            spell->yieldedLampId = lamp->light.nativeId;
            std::memcpy(spell->yieldedLampPosition, lamp->light.position, sizeof(spell->yieldedLampPosition));
            spell->yieldedLampWeight = lamp->weight;
        }
        lamp->slotted = false;
        lamp->evicted = false;
        lamp->yieldsToSpell = false;
        lamp->weight = 0.0f;
        lamp->challengeCaptures = 0;
        ++m_activity.evictions;
        seated = true;
    }
}

const LocalLightStabiliser::Entry* LocalLightStabiliser::YieldedLamp(const Entry& spell) const
{
    const Entry* nearest = nullptr;
    double nearestSquared = 0.0;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        const Entry& entry = m_entries[i];
        if (entry.slotted || IsSpell(entry.light) || entry.light.nativeId != spell.yieldedLampId)
            continue;
        LocalPointLight held;
        std::memcpy(held.position, spell.yieldedLampPosition, sizeof(held.position));
        const double distanceSquared = SquaredDistance(entry.light, held);
        if (!nearest || distanceSquared < nearestSquared)
        {
            nearest = &entry;
            nearestSquared = distanceSquared;
        }
    }
    return nearest;
}

void LocalLightStabiliser::ReturnYieldedLamps(const Entry* released, uint32_t count)
{
    for (uint32_t i = 0; i < count; ++i)
        if (const Entry* lamp = YieldedLamp(released[i]))
        {
            Entry& returning = m_entries[lamp - m_entries];
            returning.reclaimsSlot = true;
            returning.reclaimedWeight = released[i].yieldedLampWeight;
        }
}

uint32_t LocalLightStabiliser::AdoptOrphanedEvictions(Entry& weakestEvicted, uint32_t orphans)
{
    uint32_t adopted = 0;
    for (; adopted < orphans; ++adopted)
    {
        Entry* heir = nullptr;
        for (uint32_t i = 0; i < m_count; ++i)
        {
            Entry& entry = m_entries[i];
            if (entry.slotted || !entry.present || entry.heirToEvictedSlot ||
                engine::OutranksBySource(weakestEvicted.light, entry.light) ||
                entry.smoothedPriority <= kLocalLightSwapMargin * weakestEvicted.smoothedPriority)
                continue;
            if (!heir || entry.smoothedPriority > heir->smoothedPriority)
                heir = &entry;
        }
        if (!heir)
            break;
        heir->heirToEvictedSlot = true;
        heir->challengeCaptures = 0;
        weakestEvicted.yieldsToSpell = weakestEvicted.yieldsToSpell || heir->light.source == LocalLightSource::Spell;
    }
    return adopted;
}

void LocalLightStabiliser::CancelEvictionsWithoutHeirs()
{
    uint32_t evictions = 0;
    uint32_t waitingHeirs = 0;
    Entry* weakestEvicted = nullptr;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry& entry = m_entries[i];
        evictions += entry.slotted && entry.evicted ? 1 : 0;
        waitingHeirs += !entry.slotted && entry.present && entry.heirToEvictedSlot ? 1 : 0;
        if (entry.slotted && entry.evicted &&
            (!weakestEvicted || entry.smoothedPriority < weakestEvicted->smoothedPriority))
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

void LocalLightStabiliser::CallOffLeastFadedEvictions(uint32_t count)
{
    for (; count > 0; --count)
    {
        Entry* leastFaded = nullptr;
        for (uint32_t i = 0; i < m_count; ++i)
        {
            Entry& entry = m_entries[i];
            if (entry.slotted && entry.evicted && (!leastFaded || entry.weight > leastFaded->weight))
                leastFaded = &entry;
        }
        leastFaded->evicted = false;
        leastFaded->yieldsToSpell = false;
    }
}

void LocalLightStabiliser::ChallengeWeakestSlot()
{
    uint32_t vacating = 0;
    uint32_t waitingHeirs = 0;
    Entry* weakest = nullptr;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry& entry = m_entries[i];
        if (entry.slotted && (entry.evicted || !entry.present))
            ++vacating;
        else if (entry.slotted && (!weakest || YieldsSlotBefore(entry, *weakest)))
            weakest = &entry;
        if (!entry.slotted && entry.present && entry.heirToEvictedSlot)
            ++waitingHeirs;
    }
    if (!weakest || vacating > waitingHeirs)
        return;
    Entry* challenger = nullptr;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry& entry = m_entries[i];
        if (entry.slotted || !entry.present || entry.heirToEvictedSlot)
            continue;
        if (engine::OutranksBySource(weakest->light, entry.light))
        {
            entry.challengeCaptures = 0;
            continue;
        }
        if (entry.smoothedPriority > kLocalLightSwapMargin * weakest->smoothedPriority)
            ++entry.challengeCaptures;
        else
            entry.challengeCaptures = 0;
        if (entry.challengeCaptures >= kLocalLightSwapCaptures &&
            (!challenger || entry.smoothedPriority > challenger->smoothedPriority))
            challenger = &entry;
    }
    if (!challenger)
        return;
    weakest->evicted = true;
    weakest->yieldsToSpell = challenger->light.source == LocalLightSource::Spell;
    challenger->challengeCaptures = 0;
    challenger->heirToEvictedSlot = true;
    ++m_activity.evictions;
    LogSpellEvent(*weakest, "evicted by a stronger spell light");
}

void LocalLightStabiliser::RemoveSpentEntries()
{
    Entry released[kMaxLocalPointLights];
    uint32_t releasedCount = 0;
    uint32_t kept = 0;
    for (uint32_t i = 0; i < m_count; ++i)
    {
        Entry entry = m_entries[i];
        const bool shining = entry.present && !entry.evicted && !entry.outOfView;
        const bool briefMiss = !entry.present && !entry.evicted && !entry.outOfView &&
                               ++entry.absentCaptures < kLocalLightSwapCaptures;
        if (entry.slotted && entry.weight <= 0.0f && !shining && !briefMiss)
        {
            if (!entry.outOfView)
                ++m_activity.fadeOuts;
            LogSpellEvent(entry, "removed from its slot");
            if (entry.holdsYieldedLamp && releasedCount < kMaxLocalPointLights)
                released[releasedCount++] = entry;
            entry.holdsYieldedLamp = false;
            entry.slotted = false;
            entry.evicted = false;
            entry.yieldsToSpell = false;
            entry.challengeCaptures = 0;
        }
        if (entry.slotted || entry.present)
            m_entries[kept++] = entry;
        else
            LogSpellEvent(entry, "forgotten");
    }
    m_count = kept;
    ReturnYieldedLamps(released, releasedCount);
}

void LocalLightStabiliser::WriteOutput(LocalLightInputs& lights)
{
    uint32_t order[kLocalLightEntries];
    uint32_t count = 0;
    for (uint32_t i = 0; i < m_count && count < kMaxLocalPointLights; ++i)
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
    for (uint32_t i = 0; i < count; ++i)
    {
        Entry& entry = m_entries[order[i]];
        if (!entry.shone && entry.weight > 0.0f)
        {
            entry.shone = true;
            entry.holdsYieldedLamp = false;
            LogSpellEvent(entry, "shining");
        }
        const Entry* yielded = entry.holdsYieldedLamp ? YieldedLamp(entry) : nullptr;
        LocalPointLight light = yielded ? yielded->light : entry.light;
        const float fade = EasedFade(yielded ? entry.yieldedLampWeight : entry.weight);
        for (int channel = 0; channel < 3; ++channel)
            light.uploadedColor[channel] *= fade;
        lights.pointLights[i] = light;
    }
    lights.pointLightCount = count;
    std::memcpy(m_held, lights.pointLights, sizeof(m_held));
    m_heldCount = count;
}

void LocalLightStabiliser::LogSpellEvent(const Entry& entry, const char* event, const Entry* displaced)
{
    if (!IsSpell(entry.light) || !LogEnabled(LogLevel::Debug) || !m_spellLog.Admit(m_lastSeconds, "spell lights"))
        return;
    const unsigned id = static_cast<unsigned>(entry.light.nativeId);
    const float peak =
        std::max({entry.light.uploadedColor[0], entry.light.uploadedColor[1], entry.light.uploadedColor[2]});
    if (displaced)
        VF_LOG_DEBUG("spell light %08X, capture %u at %.3f s: %s, priority %.5f, uploaded peak %.4f, reach %.1f yd; "
                     "lamp %08X (priority %.5f, weight %.2f) gave up its slot",
                     id, m_lastFrame, m_lastSeconds, event, entry.smoothedPriority, peak, entry.light.cutoff,
                     static_cast<unsigned>(displaced->light.nativeId), displaced->smoothedPriority, displaced->weight);
    else
        VF_LOG_DEBUG("spell light %08X, capture %u at %.3f s: %s, priority %.5f, uploaded peak %.4f, reach %.1f yd, "
                     "weight %.2f",
                     id, m_lastFrame, m_lastSeconds, event, entry.smoothedPriority, peak, entry.light.cutoff,
                     entry.weight);
}

void LocalLightStabiliser::LogActivity(double seconds)
{
    if (seconds - m_lastLogSeconds < kLocalLightActivityLogSeconds)
        return;
    m_lastLogSeconds = seconds;
    const LocalLightActivity& now = m_activity;
    const LocalLightActivity& then = m_loggedActivity;
    if (now.admissions == then.admissions && now.evictions == then.evictions && now.fadeOuts == then.fadeOuts &&
        now.heldCaptures == then.heldCaptures)
        return;
    VF_LOG_DEBUG("local lights: %u admitted, %u evicted, %u faded out, %u captures held since the last line",
                 now.admissions - then.admissions, now.evictions - then.evictions, now.fadeOuts - then.fadeOuts,
                 now.heldCaptures - then.heldCaptures);
    m_loggedActivity = now;
}
