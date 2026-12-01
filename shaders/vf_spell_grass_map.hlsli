static const float kSpellGrassMapNearestDenominator = 1e-4;

float2 SpellGrassMapUv(float3 fromLight, float lightDistance)
{
    return fromLight.xy / max(lightDistance - fromLight.z, kSpellGrassMapNearestDenominator);
}

float SpellGrassMapDepth(float lightDistance, float inverseReach)
{
    return lightDistance * inverseReach;
}
