#include "vf_spell_grass_map.hlsli"

sampler2D sSpellGrassMap : register(s9);

float4 cSpellShadow : register(c105);
float4 cSpellShadowTrace : register(c106);
float4 cSpellGrassMapLight : register(c107);
float4 cSpellGrassMap : register(c108);

static const int kMaxShadowCapsules = 8;
static const int kRegistersPerShadowCapsule = 2;
float4 cShadowCapsules[kMaxShadowCapsules * kRegistersPerShadowCapsule] : register(c109);

static const float kSpellShadowNearestViewZ = 0.3;
static const float kSpellShadowBias = 0.02;
static const float kSpellShadowBiasPerViewZ = 0.001;
static const float kBladeThickness = 0.25;
static const float kBladeThicknessPerViewZ = 0.01;
static const float kPixelStepThicknessInSteps = 2;
static const float kSolidThicknessInSteps = 1.5;
static const float kSolidBlockerEdgeShare = 0.5;
static const float kUnitSurfaceInRadii = 1.5;
static const float kGrassMapNearestEmptyDepth = 0.999;
static const int kGrassMapTaps = 4;
static const float2 kGrassMapTapOffsets[kGrassMapTaps] = {float2(-0.5, -0.5), float2(0.5, -0.5), float2(-0.5, 0.5),
                                                          float2(0.5, 0.5)};

float ShadowedSpellSlot()
{
    return cSpellShadow.x;
}

float SpellShadowKeptLight()
{
    return cSpellShadow.y;
}

float SpellShadowClearYards()
{
    return cSpellShadow.z;
}

float SpellShadowLiftYards()
{
    return cSpellShadow.w;
}

float3 WorldUpInView()
{
    return float3(cViewToWorld[0].z, cViewToWorld[1].z, cViewToWorld[2].z);
}

float SpellShadowPixelSteps()
{
    return cSpellShadowTrace.x;
}

float SpellShadowSpacedTaps()
{
    return cSpellShadowTrace.y;
}

float FaintestShadowedSpellLight()
{
    return cSpellShadowTrace.z;
}

int ShadowCapsuleCount()
{
    return (int)cSpellShadowTrace.w;
}

float4 ShadowCapsuleBottomRadius(int capsule)
{
    return cShadowCapsules[capsule * kRegistersPerShadowCapsule];
}

float ShadowCapsuleLength(int capsule)
{
    return cShadowCapsules[capsule * kRegistersPerShadowCapsule + 1].x;
}

bool BlocksTheSpell(float behind, float rayViewZ, float thickness)
{
    return behind > kSpellShadowBias + kSpellShadowBiasPerViewZ * rayViewZ && behind < thickness;
}

float3 SpellShadowRayEnd(float3 position, float3 lightPosition)
{
    float3 toTracedLight = lightPosition + WorldUpInView() * SpellShadowLiftYards() - position;
    float tracedDistance = max(length(toTracedLight), 1e-3);
    float3 direction = toTracedLight / tracedDistance;
    float3 toLight = lightPosition - position;
    float alongToLight = dot(toLight, direction);
    float clearingOutside = dot(toLight, toLight) - SpellShadowClearYards() * SpellShadowClearYards();
    float crossing = alongToLight * alongToLight - clearingOutside;
    bool reachesTheClearing = clearingOutside < 0 || (alongToLight > 0 && crossing > 0);
    float clearingEntry = alongToLight - sqrt(max(crossing, 0));
    float traced = reachesTheClearing ? clamp(clearingEntry, 0, tracedDistance) : tracedDistance;
    float3 end = position + direction * traced;
    float nearPlaneShare = (position.z - kSpellShadowNearestViewZ) / max(position.z - end.z, 1e-6);
    return end.z < kSpellShadowNearestViewZ ? lerp(position, end, nearPlaneShare) : end;
}

float ShareInsideTheViewport(float2 startPixel, float2 pixelDelta)
{
    float2 toEdge = min((ViewportOrigin() + ViewportSize() - startPixel) / max(pixelDelta, 1e-6),
                        (ViewportOrigin() - startPixel) / min(pixelDelta, -1e-6));
    return saturate(min(toEdge.x, toEdge.y));
}

float DepthEdgeNearby(float2 pixel, float centreDepth)
{
    float4 around = float4(LinearDepth(SampleDepth(sDepth, pixel - float2(kThinSurfaceSpan, 0))),
                           LinearDepth(SampleDepth(sDepth, pixel + float2(kThinSurfaceSpan, 0))),
                           LinearDepth(SampleDepth(sDepth, pixel - float2(0, kThinSurfaceSpan))),
                           LinearDepth(SampleDepth(sDepth, pixel + float2(0, kThinSurfaceSpan))));
    float4 behind = around - centreDepth;
    return saturate(max(max(behind.x, behind.y), max(behind.z, behind.w)) / (kThinSurfaceDepthStep * centreDepth));
}

float TracedSpellShadow(float2 pixel, float3 position, float3 lightPosition)
{
    float3 end = SpellShadowRayEnd(position, lightPosition);
    float2 pixelDelta = ViewToPixel(end) - pixel;
    float share = ShareInsideTheViewport(pixel, pixelDelta);
    float pixelLength = length(pixelDelta) * share;
    [branch] if (pixelLength < 1)
        return 1;
    float2 inverseZ = float2(1 / position.z, lerp(1 / position.z, 1 / end.z, share));
    float pixelSteps = min(SpellShadowPixelSteps(), pixelLength);
    float3 perPixel = float3(pixelDelta * share, inverseZ.y - inverseZ.x) / pixelLength;
    float bladeThickness = kBladeThickness + kBladeThicknessPerViewZ * position.z;
    [loop] for (int k = 1; k <= pixelSteps; ++k)
    {
        float3 sample = float3(pixel, inverseZ.x) + perPixel * k;
        float rayViewZ = 1 / sample.z;
        float behind = rayViewZ - LinearDepth(SampleDepth(sDepth, sample.xy));
        float thickness =
            max(bladeThickness, abs(rayViewZ - 1 / (sample.z + perPixel.z)) * kPixelStepThicknessInSteps);
        [branch] if (BlocksTheSpell(behind, rayViewZ, thickness))
            return 0;
    }
    [branch] if (pixelSteps >= pixelLength)
        return 1;
    float3 spacedStart = float3(pixel, inverseZ.x) + perPixel * pixelSteps;
    float3 spacedStep = (float3(pixel + pixelDelta * share, inverseZ.y) - spacedStart) / SpellShadowSpacedTaps();
    float jitter = InterleavedGradientNoise(pixel);
    [loop] for (int tap = 0; tap < SpellShadowSpacedTaps(); ++tap)
    {
        float3 sample = spacedStart + spacedStep * (tap + jitter);
        float rayViewZ = 1 / sample.z;
        float sceneViewZ = LinearDepth(SampleDepth(sDepth, sample.xy));
        float thickness = abs(rayViewZ - 1 / (sample.z + spacedStep.z)) * kSolidThicknessInSteps;
        [branch] if (BlocksTheSpell(rayViewZ - sceneViewZ, rayViewZ, max(thickness, bladeThickness)) &&
                     DepthEdgeNearby(sample.xy, sceneViewZ) < kSolidBlockerEdgeShare)
            return 0;
    }
    return 1;
}

bool GrassMapPresent()
{
    return cSpellGrassMapLight.w > 0.5;
}

float3 GrassMapLightPosition()
{
    return cSpellGrassMapLight.xyz;
}

float GrassMapInverseReach()
{
    return cSpellGrassMap.x;
}

float GrassMapBiasYards()
{
    return cSpellGrassMap.y;
}

float GrassMapTexel()
{
    return cSpellGrassMap.z;
}

float GrassMapLit(float3 position)
{
    [branch] if (!GrassMapPresent())
        return 1;
    float3 fromLight = ViewToWorldDirection(position - GrassMapLightPosition());
    [branch] if (fromLight.z >= 0)
        return 1;
    float lightDistance = length(fromLight);
    float2 uv = SpellGrassMapUv(fromLight, lightDistance) * float2(0.5, -0.5) + 0.5;
    float biased = SpellGrassMapDepth(lightDistance - GrassMapBiasYards(), GrassMapInverseReach());
    float receiver = min(biased, kGrassMapNearestEmptyDepth);
    float lit = 0;
    [unroll] for (int tap = 0; tap < kGrassMapTaps; ++tap)
    {
        float2 tapUv = uv + kGrassMapTapOffsets[tap] * GrassMapTexel();
        lit += step(receiver, tex2Dlod(sSpellGrassMap, float4(tapUv, 0, 0)).r);
    }
    return lit / kGrassMapTaps;
}

float SquaredGap(float3 rayStart, float3 ray, float3 axisStart, float3 axis)
{
    float3 between = rayStart - axisStart;
    float rayLength = dot(ray, ray);
    float axisLength = dot(axis, axis);
    float rayOnAxis = dot(ray, axis);
    float betweenOnAxis = dot(axis, between);
    float betweenOnRay = dot(ray, between);
    float parallel = rayLength * axisLength - rayOnAxis * rayOnAxis;
    float alongRay = parallel > 1e-6 ? saturate((rayOnAxis * betweenOnAxis - betweenOnRay * axisLength) / parallel) : 0;
    float alongAxis = axisLength > 1e-6 ? saturate((rayOnAxis * alongRay + betweenOnAxis) / axisLength) : 0;
    alongRay = saturate((rayOnAxis * alongAxis - betweenOnRay) / rayLength);
    float3 gap = between + ray * alongRay - axis * alongAxis;
    return dot(gap, gap);
}

float SquaredGapToAxis(float3 position, float3 axisStart, float3 axis)
{
    float3 between = position - axisStart;
    float3 gap = between - axis * saturate(dot(between, axis) / max(dot(axis, axis), 1e-6));
    return dot(gap, gap);
}

float CapsulesLit(float3 position, float3 lightPosition)
{
    float3 up = WorldUpInView();
    float3 ray = lightPosition - position;
    [loop] for (int capsule = 0; capsule < kMaxShadowCapsules; ++capsule)
    {
        [branch] if (capsule >= ShadowCapsuleCount())
            break;
        float4 bottomRadius = ShadowCapsuleBottomRadius(capsule);
        float3 axis = up * ShadowCapsuleLength(capsule);
        float radiusSquared = bottomRadius.w * bottomRadius.w;
        float unitSurfaceSquared = radiusSquared * kUnitSurfaceInRadii * kUnitSurfaceInRadii;
        [branch] if (SquaredGap(position, ray, bottomRadius.xyz, axis) < radiusSquared &&
                     SquaredGapToAxis(position, bottomRadius.xyz, axis) >= unitSurfaceSquared)
            return 0;
    }
    return 1;
}

float SpellShadow(float2 pixel, float3 position, float3 lightPosition)
{
    [branch] if (CapsulesLit(position, lightPosition) <= 0)
        return 0;
    float grass = GrassMapLit(position);
    [branch] if (grass <= 0)
        return 0;
    return grass * TracedSpellShadow(pixel, position, lightPosition);
}
