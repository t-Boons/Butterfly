#pragma once
#include "Common.hlsli"
#include "Surface.hlsli"
#include "Ibl.hlsli"

#define NUM_PROBES_PER_MODEL 2

struct ReflectionProbeModelIndices
{
    int ReflectionProbeIndices[NUM_PROBES_PER_MODEL];
};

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

float BoxWeight(float3 p, float3 boxMin, float3 boxMax, float blendDist)
{
    float3 d = min(p - boxMin, boxMax - p);
    float  m = min(d.x, min(d.y, d.z));
    return saturate(m / blendDist);
}

float3 EvaluateReflectionProbe(Surface surface, ReflectionProbe probe, Texture2D<float2> brdfLUT, SamplerState linearClampSmp)
{
    float3 reflectionDir = reflect(-surface.ViewDir, surface.Normal);
    float3 boxProjectedDir = BoxProjectReflection(reflectionDir, surface.WorldPos, probe.Position, probe.WorldMin, probe.WorldMax);

    return EvaluateIBL(surface, boxProjectedDir, probe.GetIrradianceTexture(), probe.GetPrefilterTexture(), brdfLUT, linearClampSmp);
}


void EvaluateReflectionProbeLightAndWeightFromIndices(Surface surface, ReflectionProbeModelIndices reflectionProbeModelIndices, StructuredBuffer<ReflectionProbe> allProbes, Texture2D<float2> brdfLUT, SamplerState linearClampSmp,
 out float remainingWeight, out float3 lighting)
{
    float3 probeLighting[NUM_PROBES_PER_MODEL] = { float3(0,0,0), float3(0,0,0) };
    float probeWeights[NUM_PROBES_PER_MODEL] = {0.0, 0.0};

    for(int i = 0; i < NUM_PROBES_PER_MODEL; ++i)
    {
        // If a valid probe is found.
        if(reflectionProbeModelIndices.ReflectionProbeIndices[i] >= 0)
        {
            // If the computed weight is higher than 0 so it is inside the reflection probe's influence volume.
            ReflectionProbe probe = allProbes[reflectionProbeModelIndices.ReflectionProbeIndices[i]];
            float weight = BoxWeight(surface.WorldPos, probe.WorldMin, probe.WorldMax, 0.1);
            if(weight > 0.0)
            {
                // Set the calculated probe light.
                probeWeights[i] = weight;
                probeLighting[i] = EvaluateReflectionProbe(surface, probe, brdfLUT, linearClampSmp);
            }
        }
    }

    // Sum up the probe weights and normalize if necessary, remainder should be used for sky or ambient lighting.
    float probeWeightedSum = probeWeights[0] + probeWeights[1];
    if (probeWeightedSum > 1.0) { probeWeights[0] /= probeWeightedSum; probeWeights[1] /= probeWeightedSum; probeWeightedSum = 1.0; }

    float3 probeLightingSum = probeWeights[0] * probeLighting[0] + probeWeights[1] * probeLighting[1];
    lighting = probeLightingSum;
    remainingWeight = 1.0 - probeWeightedSum;
}