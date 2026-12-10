#include "Common.hlsli"
#include "SceneData.hlsli"
#include "ViewData.hlsli"

struct BufferIndices
{
    int positionBuffer;
    uint viewDataIndex;
    uint sceneDataIndex;
    int entityRenderIndex;
    int entitySceneIndex;
};

ConstantBuffer<BufferIndices> resources : register(b0);

struct V2P
{
    float4 position : SV_Position;
    uint color : COLOR0;
};

V2P VSMain(uint vertexID : SV_VertexID)
{
    StructuredBuffer<float3> position = ResourceDescriptorHeap[resources.positionBuffer];
    ViewData viewData = GetViewData(resources.viewDataIndex);
    SceneData sceneData = GetSceneData(resources.sceneDataIndex);
    ModelData model = sceneData.GetModelData(resources.entityRenderIndex);

    float4x4 MVP = mul(viewData.Camera.ViewProj, model.ModelMatrix);

    V2P output;
    output.color = resources.entitySceneIndex + 1;
    output.position = mul(MVP, float4(position[vertexID], 1.0f));
    return output;
}

uint PSMain(V2P pixelInput) : SV_TARGET0
{
    return pixelInput.color;
}
