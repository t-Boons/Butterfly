#include "common.hlsli"
#include "Model.hlsli"
#include "Camera.hlsli"

struct BufferIndices
{
    int positionBuffer;
    int uniformIndex;
    int modelIndex;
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
    ConstantBuffer<CameraData> uniforms = ResourceDescriptorHeap[resources.uniformIndex];
    StructuredBuffer<ModelData> modelMatrices = ResourceDescriptorHeap[resources.modelIndex];

    float4x4 MVP = mul(uniforms.ViewProj, modelMatrices[resources.entityRenderIndex].ModelMatrix);

    V2P output;
    output.color = resources.entitySceneIndex + 1;
    output.position = mul(MVP, float4(position[vertexID], 1.0f));
    return output;
}

uint PSMain(V2P pixelInput) : SV_TARGET0
{
    return pixelInput.color;
}
