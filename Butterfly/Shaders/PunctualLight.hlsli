#pragma once

#include "Common.hlsli"
#include "Light.hlsli"
#include "Shadow.hlsli"
#include "Surface.hlsli"

inline float GetPointLightAttenuation(Surface surface, Light light, out float3 lightDir)
{
    float3 toLight = light.Position - surface.WorldPos;
    float distance = length(toLight);
    if (distance >= light.Range)
    {
        lightDir = 0.0;
        return 0.0;
    }

    lightDir = normalize(toLight);
    float inverseSquare = 1.0 / max(distance * distance, EPSILON);
    float rangeFade = 1.0 - saturate(distance / light.Range);
    rangeFade *= rangeFade;
    return inverseSquare * rangeFade;
}

inline float GetSpotLightAttenuation(Surface surface, Light light, out float3 lightDir)
{
    float distanceAttenuation = GetPointLightAttenuation(surface, light, lightDir);
    if (distanceAttenuation <= 0.0)
        return 0.0;

    float cone = smoothstep(light.OuterConeAngleCos, light.InnerConeAngleCos, dot(-lightDir, normalize(light.Direction)));
    return distanceAttenuation * cone;
}

inline float3 EvaluatePointLight(Surface surface, Light light)
{
    float3 lightDir;
    float attenuation = GetPointLightAttenuation(surface, light, lightDir);
    if (attenuation <= 0.0)
        return 0.0;

    return EvaluateBRDF(surface, MakeLightSample(surface, lightDir)) * attenuation * light.Color;
}

inline float3 EvaluatePointLight_PCSS(Surface surface, Light light, ShadowMap shadowMap, SamplerState blockerSmp, SamplerComparisonState pcssSmp)
{
    float3 lightDir;
    float attenuation = GetPointLightAttenuation(surface, light, lightDir);
    if (attenuation <= 0.0)
        return 0.0;

    LightSample ls = MakeLightSample(surface, lightDir);
    if (ls.NoL <= 0.0)
        return 0.0;

    float3 direction = surface.WorldPos - light.Position;
    float3 absDirection = abs(direction);
    uint faceIndex;
    if (absDirection.x >= absDirection.y && absDirection.x >= absDirection.z)
        faceIndex = direction.x >= 0.0 ? 0 : 1;
    else if (absDirection.y >= absDirection.x && absDirection.y >= absDirection.z)
        faceIndex = direction.y >= 0.0 ? 2 : 3;
    else
        faceIndex = direction.z >= 0.0 ? 4 : 5;

    float bias = 0.0008f + 0.01f * (1.0f - ls.NoL);
    float4 lightClip = mul(shadowMap.LightViewProjections[faceIndex], float4(surface.WorldPos, 1.0));
    float receiverDepth = lightClip.z / lightClip.w - bias;

    float shadow = PCSS_Shadow(shadowMap.ShadowMapTextureCube(), direction, blockerSmp, pcssSmp,
                               receiverDepth, PCSS_LIGHT_SIZE, surface.WorldPos.xy);
    if (shadow <= 0.0)
        return 0.0;

    return EvaluateBRDF(surface, ls) * attenuation * light.Color * shadow;
}

inline float3 EvaluateSpotLight(Surface surface, Light light)
{
    float3 lightDir;
    float attenuation = GetSpotLightAttenuation(surface, light, lightDir);
    if (attenuation <= 0.0)
        return 0.0;

    return EvaluateBRDF(surface, MakeLightSample(surface, lightDir)) * attenuation * light.Color;
}

inline float3 EvaluateSpotLight_PCSS(Surface surface, Light light, ShadowMap shadowMap, SamplerState blockerSmp, SamplerComparisonState pcssSmp)
{
    float3 lightDir;
    float attenuation = GetSpotLightAttenuation(surface, light, lightDir);
    if (attenuation <= 0.0)
        return 0.0;

    LightSample ls = MakeLightSample(surface, lightDir);
    if (ls.NoL <= 0.0)
        return 0.0;

    float4 lightClip = mul(shadowMap.LightViewProjections[0], float4(surface.WorldPos, 1.0));
    float3 lightNDC = lightClip.xyz / lightClip.w;
    float2 uv = float2(lightNDC.x * 0.5 + 0.5, -lightNDC.y * 0.5 + 0.5);

    float shadow = 1.0;
    if (!(any(uv < 0.0) || any(uv > 1.0) || lightNDC.z < 0.0 || lightNDC.z > 1.0))
    {
        float bias = 0.0008f + 0.01f * (1.0f - ls.NoL);
        float3 projectedPos = float3(uv, lightNDC.z - bias);
        shadow = PCSS_Shadow(shadowMap.ShadowMapTexture2D(), blockerSmp, pcssSmp, projectedPos,
                             PCSS_LIGHT_SIZE, surface.WorldPos.xy);
        if (shadow <= 0.0)
            return 0.0;
    }

    return EvaluateBRDF(surface, ls) * attenuation * light.Color * shadow;
}

float3 EvaluateDirectionalLight(Surface surface, float3 lightColor, float3 lightDirection) 
{
    LightSample ls = MakeLightSample(surface, normalize(-lightDirection));

    float3 brdf = EvaluateBRDF(surface, ls);
    if (ls.NoL <= 0.0)
    {
        return float3(0.0, 0.0, 0.0);
    }

    return brdf * lightColor;
}

float3 EvaluateDirectionalLight_PCSS(Surface surface, ShadowMap shadowMap, float3 lightColor, float3 lightDirection, SamplerState blockerSmp, SamplerComparisonState pcssSmp)
{
    LightSample ls = MakeLightSample(surface, normalize(-lightDirection));

    float3 brdf = EvaluateBRDF(surface, ls);
    if (ls.NoL <= 0.0)
    {
        return float3(0.0, 0.0, 0.0);
    }

    float bias = 0.0009f + 0.015f * (1.0f - ls.NoL);
    float shadow = PCSS_CSM_Shadow(shadowMap, surface.WorldPos, surface.WorldDepth, bias,
                                   blockerSmp, pcssSmp);
    return brdf * lightColor * shadow;
}
