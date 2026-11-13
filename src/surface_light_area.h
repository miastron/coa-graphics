#pragma once

#include <d3d9.h>

#include <cstdint>

constexpr float kFaintestSurfaceLight = 1.0f / 1024.0f;
constexpr float kSpellHalfLightShareOfReach = 0.25f;

struct SurfaceLight
{
    float viewPosition[3];
    float cutoff;
    float colour[3];
    float strength;
    float attenuation[3];
    bool spell = false;
};

struct SurfaceLightArea
{
    RECT inViewport = {};
    float share = 0.0f;
    float shareOfLightsApart = 0.0f;

    bool Empty() const { return share <= 0.0f; }
};

float SpellHalfLightDistance(float reach);
float SpellSurfaceFalloff(float distance, float reach);
float SurfaceLightRadius(const SurfaceLight& light, uint32_t lightsOnSurfaces);
SurfaceLightArea ProjectSurfaceLights(const SurfaceLight* lights, uint32_t count, const float* glProjection,
                                      const D3DVIEWPORT9& vp);
SurfaceLightArea WholeViewport(const D3DVIEWPORT9& vp);
