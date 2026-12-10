#pragma once
#include "Common.hlsli"
#include "Surface.hlsli"
#include "Ibl.hlsli"

struct ReflectionProbe
{
    float4x4 ViewProjection[6];
    float3 WorldMin;
    float3 WorldMax;
    float3 Position;
    int ColorTextureIndex;
	int IrradianceTextureIndex;
	int PrefilterTextureIndex;

    TextureCube<float4> GetColorTexture()
    {
        return ResourceDescriptorHeap[ColorTextureIndex];
    }
    TextureCube<float4> GetIrradianceTexture()
    {
        return ResourceDescriptorHeap[IrradianceTextureIndex];
    }
    TextureCube<float4> GetPrefilterTexture()
    {
        return ResourceDescriptorHeap[PrefilterTextureIndex];
    }
};


float3 BoxProjectReflection(float3 reflectionDir, float3 worldPosition, float3 capturePosition, float3 boxMin, float3 boxMax)
{
    float tExit = 1e30;

    [unroll]
    for (int axis = 0; axis < 3; ++axis)
    {
        float direction = reflectionDir[axis];

        if (abs(direction) > EPSILON)
        {
            float wall = direction > 0.0 ? boxMax[axis] : boxMin[axis];
            float t = (wall - worldPosition[axis]) / direction;
            tExit = min(tExit, t);
        }
    }

    return (worldPosition - capturePosition) + reflectionDir * tExit;
}


float3 EvaluateReflectionProbe(Surface surface, ReflectionProbe probe, Texture2D<float2> brdfLUT, SamplerState linearClampSmp)
{
    float3 reflectionDir = reflect(-surface.ViewDir, surface.Normal);
    float3 boxProjectedDir = BoxProjectReflection(reflectionDir, surface.WorldPos, probe.Position, probe.WorldMin, probe.WorldMax);

    return EvaluateIBL(surface, boxProjectedDir, probe.GetIrradianceTexture(), probe.GetPrefilterTexture(), brdfLUT, linearClampSmp);
}
