#include "Common.hlsli"
#include "ViewData.hlsli"

struct Vertex
{
    float3 Position;
    float4 Color;
};

struct BufferIndices
{
    uint viewDataIndex;
    int vertexIndex;
};

ConstantBuffer<BufferIndices> resources : register(b0);

struct V2P
{
    float4 position : SV_Position;
    float4 color : COLOR0;
};

V2P VSMain(uint vertexID : SV_VertexID)
{
    ViewData viewData = GetViewData(resources.viewDataIndex);
    StructuredBuffer<Vertex> vertices = ResourceDescriptorHeap[resources.vertexIndex];

    float4x4 MVP = viewData.Camera.ViewProj;
    
    V2P output;
    output.color = vertices[vertexID].Color;
    output.position = mul(MVP, float4(vertices[vertexID].Position, 1.0f));
    return output;
}

float4 PSMain(V2P pixelInput) : SV_TARGET0
{
    return pixelInput.color;
}
