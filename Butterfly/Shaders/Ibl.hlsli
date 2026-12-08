#pragma once
#include "Common.hlsli"
#include "Surface.hlsli"

float3 EvaluateIBL(Surface surface, TextureCube<float4> enviromentMap, TextureCube<float4> prefilterMap, Texture2D<float2> brdfLUT, SamplerState linearClampSMP)
{
    float3 F = F_SchlickRoughness(surface.F0, surface.NoV, surface.Roughness);
    float3 kD = (1.0 - F) * (1.0 - surface.Metallic);

    float3 irradiance = enviromentMap.Sample(linearClampSMP, surface.Normal).rgb;
    float3 diffuse = kD * irradiance * surface.Albedo.rgb;

    uint pw, ph, mipCount;
    prefilterMap.GetDimensions(0, pw, ph, mipCount);

    float3 reflected = reflect(-surface.ViewDir, surface.Normal);

    float3 prefiltered = prefilterMap.SampleLevel(linearClampSMP, reflected, surface.Roughness * (mipCount - 1)).rgb;
    float2 brdf = brdfLUT.Sample(linearClampSMP, float2(surface.NoV, surface.Roughness)).rg;
    float3 specular = prefiltered * (F * brdf.x + brdf.y);

    return diffuse + specular;
}

float3 EvaluateAmbientLight(Surface surface, float3 ambientColor) 
{
    float3 F = F_SchlickRoughness(surface.F0, surface.NoV, surface.Roughness);
    float3 kD = (1.0 - F) * (1.0 - surface.Metallic);
    return surface.Albedo.rgb * kD * ambientColor;
}