#include "Common.hlsli"
#include "SceneData.hlsli"
#include "Shadow.hlsli"

struct ShadowBindings
{
    uint sceneDataIndex;
    uint positionBuffer;
    uint shadowMapBuffer;
    uint lightIndex;
    uint modelIndex;
    uint slice;
};

ConstantBuffer<ShadowBindings> resources : register(b0);

struct V2P
{
    float4 position : SV_Position;
};

V2P VSMain(uint vertexID : SV_VertexID)
{
    SceneData sceneData = GetSceneData(resources.sceneDataIndex);
    ModelData model = sceneData.GetModelData(resources.modelIndex);
    StructuredBuffer<float3> position = ResourceDescriptorHeap[resources.positionBuffer];
    
    StructuredBuffer<ShadowMap> shadowMaps = ResourceDescriptorHeap[resources.shadowMapBuffer];
    float4x4 lightViewProjection = shadowMaps[resources.lightIndex].LightViewProjections[resources.slice];
    float4x4 MVP = mul(lightViewProjection, model.ModelMatrix);
    
    V2P output;
    output.position = mul(MVP, float4(position[vertexID], 1.0f));
    return output;
}
