#pragma once

#include "Camera.hlsli"
#include "Shadow.hlsli"
#include "ReflectionProbe.hlsli"

struct ViewData
{
    int ShadowMapBuffer;
    int NumShadowMaps;

    int ReflectionProbeModelIndicesBuffer;
    int NumReflectionProbeModelIndices;
    CameraData Camera;

    int GetNumShadowMaps() { return NumShadowMaps; }
    int GetNumReflectionProbeModelIndices() { return NumReflectionProbeModelIndices; }

    ReflectionProbeModelIndices GetReflectionProbeModelIndices(int index)
    {
        if(index < 0 || index >= NumReflectionProbeModelIndices)
        {
            ReflectionProbeModelIndices indices = (ReflectionProbeModelIndices)0;
            indices.ReflectionProbeIndices[0] = -1;
            indices.ReflectionProbeIndices[1] = -1;
            return indices;
        }
        
        StructuredBuffer<ReflectionProbeModelIndices> buffer = ResourceDescriptorHeap[ReflectionProbeModelIndicesBuffer];
        return buffer[index];
    }

    ShadowMap GetShadowMap(int index)
    {
        if (index < 0 || index >= NumShadowMaps)
        {
            ShadowMap shadowMap = (ShadowMap)0;
            shadowMap.ShadowMapTextureIndex = -1;
            return shadowMap;
        }

        StructuredBuffer<ShadowMap> shadowMapBuffer = ResourceDescriptorHeap[ShadowMapBuffer];
        return shadowMapBuffer[index];
    }
};

ViewData GetViewData(uint viewDataIndex)
{
    ConstantBuffer<ViewData> viewData = ResourceDescriptorHeap[viewDataIndex];
    return viewData;
}
