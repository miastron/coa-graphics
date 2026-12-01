#include "spell_shadow_units.h"

#include "fog_model.h"

#include <algorithm>
#include <cmath>

namespace
{
float GapToTheLight(const ShadowCapsule& capsule, const float light[3])
{
    const float along = std::clamp(light[2] - capsule.bottom[2], 0.0f, capsule.length);
    const float dx = light[0] - capsule.bottom[0];
    const float dy = light[1] - capsule.bottom[1];
    const float dz = light[2] - (capsule.bottom[2] + along);
    return std::sqrt(dx * dx + dy * dy + dz * dz) - capsule.radius;
}

bool AxisWithinClearRadius(const ShadowCapsule& capsule, const float light[3], float clearYards)
{
    const float dx = light[0] - capsule.bottom[0];
    const float dy = light[1] - capsule.bottom[1];
    return dx * dx + dy * dy < clearYards * clearYards;
}

struct RankedCapsule
{
    ShadowCapsule capsule;
    float gap;
};
}

ShadowCapsule UnitCapsule(const WaterContact& unit)
{
    const float radius = std::min(unit.radius, 0.5f * unit.height);
    return {{unit.position[0], unit.position[1], unit.position[2] + radius}, radius, unit.height - 2.0f * radius};
}

ShadowCapsules SelectShadowCapsules(const WaterContactFrame& units, const float light[3], float reach,
                                    float clearYards)
{
    RankedCapsule ranked[kMaxWaterContacts] = {};
    uint32_t candidates = 0;
    for (uint32_t i = 0; i < std::min(units.count, kMaxWaterContacts); ++i)
    {
        const WaterContact& unit = units.contacts[i];
        if (!(unit.height > 0.0f && unit.radius > 0.0f))
            continue;
        const ShadowCapsule capsule = UnitCapsule(unit);
        if (AxisWithinClearRadius(capsule, light, clearYards))
            continue;
        const float gap = GapToTheLight(capsule, light);
        if (gap > 0.0f && gap < reach)
            ranked[candidates++] = {capsule, gap};
    }
    std::stable_sort(ranked, ranked + candidates,
                     [](const RankedCapsule& a, const RankedCapsule& b) { return a.gap < b.gap; });
    ShadowCapsules selected;
    selected.count = std::min(candidates, kMaxShadowCapsules);
    for (uint32_t i = 0; i < selected.count; ++i)
        selected.capsules[i] = ranked[i].capsule;
    return selected;
}

void PackShadowCapsules(const ShadowCapsules& capsules, const float* camPos, const float* cameraRelativeView,
                        float registers[kShadowCapsuleRegisters][4])
{
    for (uint32_t i = 0; i < capsules.count; ++i)
    {
        const ShadowCapsule& capsule = capsules.capsules[i];
        const float relative[3] = {capsule.bottom[0] - camPos[0], capsule.bottom[1] - camPos[1],
                                   capsule.bottom[2] - camPos[2]};
        float* const bottom = registers[i * kRegistersPerShadowCapsule];
        float* const extent = registers[i * kRegistersPerShadowCapsule + 1];
        TransformDirection(relative, cameraRelativeView, bottom);
        bottom[3] = capsule.radius;
        extent[0] = capsule.length;
        extent[1] = 0.0f;
        extent[2] = 0.0f;
        extent[3] = 0.0f;
    }
}
