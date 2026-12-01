#pragma once

#include "engine_actors.h"

#include <d3d9.h>

#include <cstdint>

constexpr uint32_t kMaxShadowCapsules = 8;
constexpr UINT kShadowCapsuleRegister = 109;
constexpr UINT kRegistersPerShadowCapsule = 2;
constexpr UINT kShadowCapsuleRegisters = kMaxShadowCapsules * kRegistersPerShadowCapsule;

struct ShadowCapsule
{
    float bottom[3];
    float radius;
    float length;
};

struct ShadowCapsules
{
    ShadowCapsule capsules[kMaxShadowCapsules] = {};
    uint32_t count = 0;
};

ShadowCapsule UnitCapsule(const WaterContact& unit);
ShadowCapsules SelectShadowCapsules(const WaterContactFrame& units, const float light[3], float reach,
                                    float clearYards);
void PackShadowCapsules(const ShadowCapsules& capsules, const float* camPos, const float* cameraRelativeView,
                        float registers[kShadowCapsuleRegisters][4]);
