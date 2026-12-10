#include "Common.hlsli"
#include "Brdf.hlsli"
#include "Shadow.hlsli"
#include "Normal.hlsli"
#include "Surface.hlsli"
#include "SceneData.hlsli"
#include "ViewData.hlsli"
#include "Model.hlsli"
#include "Light.hlsli"
#include "Ibl.hlsli"
#include "PunctualLight.hlsli"

struct ReflectionProbeBindings
{
    uint sceneDataIndex;
    uint viewDataIndex;
    int reflectionProbeIndex;
    int reflectionProbeProjectionFaceIndex;

    int meshIndex;
    int modelIndex;
    int materialIndex;

    int linearClampSamplerIndex;
    int blockerSamplerIndex;
    int pcssShadowSamplerIndex;

    int skyboxTextureIndex;
    int irradianceTextureIndex;
    int prefilterTextureIndex;
    int brdfLUTTextureIndex;

    SamplerState GetBlockerSmp()
    {
        return SamplerDescriptorHeap[blockerSamplerIndex];
    }

    SamplerComparisonState GetPCSSShadowSmp()
    {
        return SamplerDescriptorHeap[pcssShadowSamplerIndex];
    }

    SamplerState GetLinearClampSmp()
    {
        return SamplerDescriptorHeap[linearClampSamplerIndex];
    }

    TextureCube<float4> GetSkyboxTexture()
    {
        return ResourceDescriptorHeap[skyboxTextureIndex];
    }

    TextureCube<float4> GetIrradianceTexture()
    {
        return ResourceDescriptorHeap[irradianceTextureIndex];
    }

    TextureCube<float4> GetPrefilterTexture()
    {
        return ResourceDescriptorHeap[prefilterTextureIndex];
    }

    Texture2D<float2> GetBrdfLUTTexture()
    {
        return ResourceDescriptorHeap[brdfLUTTextureIndex];
    }
};

ConstantBuffer<ReflectionProbeBindings> resources : register(b0);

struct V2P
{
    float4 position : SV_Position;
    float3 fragPos : WORLDPOS;
    float3 normal : NORMAL;
    float4 tangent : TANGENT;
    float2 texCoord : TEXCOORD0;
};

V2P VSMain(uint vertexID : SV_VertexID)
{
    SceneData sceneData = GetSceneData(resources.sceneDataIndex);
    ReflectionProbe reflectionProbe = sceneData.GetReflectionProbe(resources.reflectionProbeIndex);
    ModelData model = sceneData.GetModelData(resources.modelIndex);
    Mesh mesh = sceneData.GetMesh(resources.meshIndex);

    float4x4 viewProjection = reflectionProbe.ViewProjection[resources.reflectionProbeProjectionFaceIndex];

    float3 position = mesh.GetPosition(vertexID);
    float3 normal = mesh.GetNormal(vertexID);
    float4 tangent = mesh.GetTangent(vertexID);
    float2 texCoord = mesh.GetUV(vertexID);

    float4 worldPos = mul(model.ModelMatrix, float4(position, 1.0));

    V2P output;
    output.position =  mul(viewProjection, worldPos);
    output.normal = mul((float3x3) model.NormalMatrix, normal);
    output.tangent = float4(mul((float3x3)model.ModelMatrix, tangent.xyz), tangent.w);
    output.texCoord = texCoord;
    output.fragPos = worldPos.xyz;
    return output;
}

float4 PSMain(V2P pixelInput) : SV_TARGET0
{
    SceneData sceneData = GetSceneData(resources.sceneDataIndex);
    ViewData viewData = GetViewData(resources.viewDataIndex);

    MaterialData material = sceneData.GetMaterial(resources.materialIndex);
    ReflectionProbe reflectionProbe = sceneData.GetReflectionProbe(resources.reflectionProbeIndex);

    Surface surface = GetSurface(material, pixelInput.fragPos, viewData.GetCameraDepth(pixelInput.fragPos), pixelInput.normal, pixelInput.tangent, pixelInput.texCoord, reflectionProbe.Position);

    float3 lighting;
    if(resources.irradianceTextureIndex >= 0)
    {
        float3 reflectedDirection = reflect(-surface.ViewDir, surface.Normal);
        lighting = EvaluateIBL(surface,
                    reflectedDirection,
                    resources.GetIrradianceTexture(),
                    resources.GetPrefilterTexture(),
                    resources.GetBrdfLUTTexture(),
                    resources.GetLinearClampSmp());
    }
    else
    {
        lighting = EvaluateAmbientLight(surface, float3(0.05, 0.05, 0.07));
    }


    SamplerComparisonState pcssShadowSmp = resources.GetPCSSShadowSmp();
    SamplerState blockerSmp = resources.GetBlockerSmp();

    for (int i = 0; i < sceneData.GetNumLights(); i++)
    {
        Light light = sceneData.GetLight(i);

        ShadowMap shadowMap = viewData.GetShadowMap(i);

        if (light.Type == 0) // Directional light
        {
            if (shadowMap.HasShadowMap())
                lighting += EvaluateDirectionalLight_PCSS(surface, shadowMap, light.Color, light.Direction, resources.GetBlockerSmp(), resources.GetPCSSShadowSmp());
            else
                lighting += EvaluateDirectionalLight(surface, light.Color, light.Direction);
            continue;
        }

        if (light.Type == 1) // Point light
        {
            if (shadowMap.HasShadowMap())
                lighting += EvaluatePointLight_PCSS(surface, light, shadowMap, blockerSmp, pcssShadowSmp);
            else
                lighting += EvaluatePointLight(surface, light);
            continue;
        }

        if(light.Type == 2) // Spot light
        {
            if (shadowMap.HasShadowMap())
                lighting += EvaluateSpotLight_PCSS(surface, light, shadowMap, blockerSmp, pcssShadowSmp);
            else
                lighting += EvaluateSpotLight(surface, light);
            continue;
        }
    }

    float3 fragColor = lighting.xyz + surface.Emissive * material.EmissiveColor.rgb;
    return float4(fragColor, 1.0);
}
