struct BufferIndices
{
    int textureIndex;
};

ConstantBuffer<BufferIndices> resources : register(b0);

struct V2P
{
    float4 Position : SV_Position;
    float2 UV : TEXCOORD0;
};

float4 main(V2P input) : SV_Target
{
    Texture2D<float4> source = ResourceDescriptorHeap[resources.textureIndex];
    uint2 size;
    source.GetDimensions(size.x, size.y);
    int2 pixelCoord = int2(input.UV * size);
    float3 color = source.Load(int3(pixelCoord, 0)).xyz;

    float3 encoded = 1.055 * pow(max(color, 0.0), 1.0 / 2.4) - 0.055;
    return float4(lerp(color * 12.92, encoded, step(0.0031308, color)), 1.0f);
}
