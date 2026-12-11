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
