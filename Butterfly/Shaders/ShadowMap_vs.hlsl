#include "Common.hlsli"
#include "Shadow.hlsli"
#include "Camera.hlsli"
#include "Model.hlsli"

struct BufferIndices
{
    int positionBuffer;
    int cameraDataIndex;
    int shadowMapBufferIndex;
    int shadowMapIndex;
    int modelDataBufferIndex;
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
    ConstantBuffer<CameraData> cameraData = ResourceDescriptorHeap[resources.cameraDataIndex];
    StructuredBuffer<ShadowMap> shadowMaps = ResourceDescriptorHeap[resources.shadowMapBufferIndex];
    StructuredBuffer<ModelData> modelMatrices = ResourceDescriptorHeap[resources.modelDataBufferIndex];
    StructuredBuffer<float3> position = ResourceDescriptorHeap[resources.positionBuffer];
    
    float4x4 MVP = mul(shadowMaps[resources.shadowMapIndex].LightViewProjections[resources.cascadeIndex], modelMatrices[resources.entityIndex].ModelMatrix);
    
    V2P output;
    output.position = mul(MVP, float4(position[vertexID], 1.0f));
    return output;
}