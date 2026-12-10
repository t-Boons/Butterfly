#include "Common.hlsli"
#include "ViewData.hlsli"

struct BufferIndices
{
    uint viewDataIndex;
    int skyboxSampler;
    int skyboxTexture;
};

ConstantBuffer<BufferIndices> resources : register(b0);

struct V2P
{
    float4 Position : SV_Position;
    float2 UV : TEXCOORD0;
};

float4 PSMain(V2P input) : SV_Target
{
    float2 ndc = float2(input.UV.x * 2.0 - 1.0, 1.0 - input.UV.y * 2.0);
    
    CameraData camera = GetViewData(resources.viewDataIndex).Camera;
    SamplerState skyboxSampler = SamplerDescriptorHeap[resources.skyboxSampler];
    TextureCube<float4> skybox = ResourceDescriptorHeap[resources.skyboxTexture];
    
    float4 viewPosition = mul(float4(ndc, 1.0, 1.0), camera.InvProj);
    float3 viewDirection = normalize(viewPosition.xyz / viewPosition.w);
    float3 worldDirection = normalize(mul(float4(viewDirection, 0.0), camera.InvView).xyz);

    return skybox.Sample(skyboxSampler, worldDirection);
}
