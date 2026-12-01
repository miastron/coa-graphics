#include "vf_spell_grass_map.hlsli"

float4 cCasterLight : register(c0);
float4 cCasterTarget : register(c1);

struct CasterVertex
{
    float4 clip : POSITION;
    float3 fromLight : TEXCOORD0;
};

CasterVertex main(float3 world : POSITION)
{
    CasterVertex vertex;
    float3 fromLight = world - cCasterLight.xyz;
    float lightDistance = length(fromLight);
    vertex.clip = float4(SpellGrassMapUv(fromLight, lightDistance) + cCasterTarget.xy,
                         SpellGrassMapDepth(lightDistance, cCasterLight.w), 1);
    vertex.fromLight = fromLight;
    return vertex;
}
