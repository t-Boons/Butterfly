#pragma once

struct ReflectionProbe
{
    float4x4 ProbeProjections[6];
    float3 WorldMin;
    float3 WorldMax;
};