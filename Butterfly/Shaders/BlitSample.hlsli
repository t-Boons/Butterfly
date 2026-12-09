struct BufferIndices
{
    int textureIndex;
    int samplerIndex;
};

ConstantBuffer<BufferIndices> resources : register(b0);

struct V2P
{
    float4 Position : SV_Position;
    float2 UV : TEXCOORD0;
};

float4 SampleBlitSource(float2 uv)
{
    SamplerState linearSampler = SamplerDescriptorHeap[resources.samplerIndex];
#ifdef BLIT_SOURCE_ARRAY
    Texture2DArray<float4> source = ResourceDescriptorHeap[resources.textureIndex];
    return source.SampleLevel(linearSampler, float3(uv, 0), 0);
#else
    Texture2D<float4> source = ResourceDescriptorHeap[resources.textureIndex];
    return source.SampleLevel(linearSampler, uv, 0);
#endif
}
