#pragma once


bool IsPointInsideAabb(float3 p, float3 min, float3 max)
{
    return all(p >= min) && all(p <= max);
}