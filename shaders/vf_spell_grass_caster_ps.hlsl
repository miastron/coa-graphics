#include "vf_spell_grass_map.hlsli"

float4 cCaster : register(c0);

float CasterInverseReach()
{
    return cCaster.x;
}

float ClearingYards()
{
    return cCaster.y;
}

float4 main(float3 fromLight : TEXCOORD0) : COLOR0
{
    float lightDistance = length(fromLight);
    clip(fromLight.z > 0 || lightDistance < ClearingYards() ? -1 : 1);
    return SpellGrassMapDepth(lightDistance, CasterInverseReach());
}
