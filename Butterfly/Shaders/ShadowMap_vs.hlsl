#include "Common.hlsli"
#include "SceneData.hlsli"
#include "ViewData.hlsli"

struct BufferIndices
{
    int positionBuffer;
    uint sceneDataIndex;
    uint viewDataIndex;
    int shadowMapIndex;
    int entityIndex;
    int cascadeIndex;
};

ConstantBuffer<BufferIndices> resources : register(b0);

struct V2P
{
    float4 position : SV_Position;
};

V2P VSMain(uint vertexID : SV_VertexID)
{
    SceneData sceneData = GetSceneData(resources.sceneDataIndex);
    ViewData viewData = GetViewData(resources.viewDataIndex);
    ShadowMap shadowMap = viewData.GetShadowMap(resources.shadowMapIndex);
    ModelData model = sceneData.GetModelData(resources.entityIndex);
    StructuredBuffer<float3> position = ResourceDescriptorHeap[resources.positionBuffer];
    
    float4x4 MVP = mul(shadowMap.LightViewProjections[resources.cascadeIndex], model.ModelMatrix);
    
    V2P output;
    output.position = mul(MVP, float4(position[vertexID], 1.0f));
    return output;
}
