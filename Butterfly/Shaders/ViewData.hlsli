#pragma once

#include "Camera.hlsli"
#include "Shadow.hlsli"

struct ViewData
{
    int ShadowMapBuffer;
    int NumShadowMaps;
    CameraData Camera;

    int GetNumShadowMaps() { return NumShadowMaps; }

    ShadowMap GetShadowMap(int index)
    {
        StructuredBuffer<ShadowMap> shadowMapBuffer = ResourceDescriptorHeap[ShadowMapBuffer];
        return shadowMapBuffer[index];
    }

    float GetCameraDepth(float3 worldPosition)
    {
        float3 forward = mul(Camera.InvView, float4(0.0, 0.0, 1.0, 0.0)).xyz;
        return dot(worldPosition - Camera.Position, forward);
    }
};

ViewData GetViewData(uint viewDataIndex)
{
    ConstantBuffer<ViewData> viewData = ResourceDescriptorHeap[viewDataIndex];
    return viewData;
}
