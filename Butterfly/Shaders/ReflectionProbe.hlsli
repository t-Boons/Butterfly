#pragma once

struct ReflectionProbe
{
    float4x4 ViewProjection[6];
    float3 WorldMin;
    float3 WorldMax;
    int ColorTextureIndex;
	int IrradianceTextureIndex;
	int PrefilterTextureIndex;
};