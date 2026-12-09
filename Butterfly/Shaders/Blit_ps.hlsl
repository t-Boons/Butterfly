#include "BlitSample.hlsli"

float4 PSMain(V2P input) : SV_Target
{
    return SampleBlitSource(input.UV);
}
