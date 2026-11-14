#include "vf_local_light_layout.h"

float4 cLocalLightControl : register(c53);
sampler2D sLocalLights : register(s8);

float LocalLightCount()
{
    return cLocalLightControl.x;
}

float LocalLightReachLimit()
{
    return cLocalLightControl.y;
}

float LocalLightPhaseG()
{
    return cLocalLightControl.z;
}

float SurfaceLightCount()
{
    return cLocalLightControl.w;
}

float4 LocalLightParameter(int index)
{
    float texel = (index + 0.5) / VF_LOCAL_LIGHT_TEXTURE_WIDTH;
    return tex2Dlod(sLocalLights, float4(texel, texel, texel, -texel));
}

float3 LocalLightColour(int light)
{
    return LocalLightParameter(light * 3 + 1).rgb;
}

float LocalLightSurfaceStrength(int light)
{
    return LocalLightParameter(light * 3 + 1).w;
}

float3 LocalLightAttenuation(int light)
{
    return LocalLightParameter(light * 3 + 2).xyz;
}

float3 LocalLightFogColour(int light)
{
    return LocalLightColour(light) * LocalLightParameter(light * 3 + 2).w;
}
