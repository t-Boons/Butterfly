#include "BlitSample.hlsli"

float4 PSMain(V2P input) : SV_Target
{
    float3 color = SampleBlitSource(input.UV).rgb;

    float3 encoded = 1.055 * pow(max(color, 0.0), 1.0 / 2.4) - 0.055;
    return float4(lerp(color * 12.92, encoded, step(0.0031308, color)), 1.0f);
}
