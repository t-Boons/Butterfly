#include "Brdf.hlsli"
#include "Sdf.hlsli"
#include "Shadow.hlsli"
#include "Normal.hlsli"
#include "Surface.hlsli"
#include "SceneData.hlsli"
#include "ViewData.hlsli"
#include "Model.hlsli"
#include "Light.hlsli"
#include "Ibl.hlsli"
#include "PunctualLight.hlsli"
#include "ReflectionProbe.hlsli"
#include "Aabb.hlsli"

struct BufferIndices
{
    uint sceneDataIndex;
    uint viewDataIndex;

    int meshIndex;
    int modelIndex;
    int materialIndex;

    int skyboxTextureIndex;
    int irradianceTextureIndex;
    int prefilterTextureIndex;
    int brdfLUTTextureIndex;

    int sdfSamplerIndex;
    int blockerSamplerIndex;
    int pcssShadowSamplerIndex;

    SamplerComparisonState GetPCSSShadowSmp()
    {
        return SamplerDescriptorHeap[pcssShadowSamplerIndex];
    }
    SamplerState GetBlockerSmp()
    {
        return SamplerDescriptorHeap[blockerSamplerIndex];
    }

    SamplerState GetLinearClampSmp()
    {
        return SamplerDescriptorHeap[sdfSamplerIndex];
    }

    TextureCube<float4> GetPrefilterTexture()
    {
        return ResourceDescriptorHeap[prefilterTextureIndex];
    }

    TextureCube<float4> GetIrradianceTexture()
    {
        return ResourceDescriptorHeap[irradianceTextureIndex];
    }

    TextureCube<float4> GetSkyboxTexture()
    {
        return ResourceDescriptorHeap[skyboxTextureIndex];
    }

    Texture2D<float2> GetBrdfLUTTexture()
    {
        return ResourceDescriptorHeap[brdfLUTTextureIndex];
    }
};

ConstantBuffer<BufferIndices> resources : register(b0);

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
    ViewData viewData = GetViewData(resources.viewDataIndex);
    ModelData model = sceneData.GetModelData(resources.modelIndex);

    Mesh mesh = sceneData.GetMesh(resources.meshIndex);
    float3 position = mesh.GetPosition(vertexID);
    float3 normal = mesh.GetNormal(vertexID);
    float4 tangent = mesh.GetTangent(vertexID);
    float2 texCoord = mesh.GetUV(vertexID);



    float4 worldPos = mul(model.ModelMatrix, float4(position, 1.0));

    V2P output;
    output.position =  mul(viewData.Camera.ViewProj, worldPos);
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

    Surface surface = GetSurface(material, pixelInput.fragPos, pixelInput.position.w, pixelInput.normal, pixelInput.tangent, pixelInput.texCoord, viewData.Camera.Position);

    ReflectionProbeModelIndices reflectionProbeModelIndices = viewData.GetReflectionProbeModelIndices(resources.modelIndex);

    float remainingWeight;
    float3 lighting;
    EvaluateReflectionProbeLightAndWeightFromIndices(surface, 
                        reflectionProbeModelIndices, 
                                          sceneData.GetReflectionProbeBuffer(), 
                                            resources.GetBrdfLUTTexture(), 
                                     resources.GetLinearClampSmp(),
                                    remainingWeight, 
                                           lighting);

    // If the sum of probe weights is less than 1, use the remaining weight for sky or ambient lighting.
    if(remainingWeight > 0.0)
    {

        if(resources.irradianceTextureIndex >= 0)
        {
            float3 reflectedDirection = reflect(-surface.ViewDir, surface.Normal);

            lighting += remainingWeight * EvaluateIBL(surface,
                                reflectedDirection,
                                resources.GetIrradianceTexture(),
                                resources.GetPrefilterTexture(),
                                resources.GetBrdfLUTTexture(),
                                resources.GetLinearClampSmp());
        }
        else
        {
            lighting += remainingWeight * EvaluateAmbientLight(surface, float3(0.05, 0.05, 0.07));
        }
    }
    

#if USE_SDF_SHADOWS
    float3 ambientLighting = lighting;
#endif

#ifdef USE_PCSS_SHADOWS
    SamplerComparisonState pcssShadowSmp = resources.GetPCSSShadowSmp();
    SamplerState blockerSmp = resources.GetBlockerSmp();
#endif

    for (int i = 0; i < sceneData.GetNumLights(); i++)
    {
        Light light = sceneData.GetLight(i);
        if (light.Type == 0) // Directional light
        {
            ShadowMap shadowMap = viewData.GetShadowMap(light.ShadowMapIndex);
            if (shadowMap.HasShadowMap())
                lighting += EvaluateDirectionalLight_PCSS(surface, shadowMap, light.Color, light.Direction, resources.GetBlockerSmp(), resources.GetPCSSShadowSmp());
            else
                lighting += EvaluateDirectionalLight(surface, light.Color, light.Direction);
            continue;
        }

        if (light.Type != 1 && light.Type != 2)
            continue;

#ifdef USE_PCSS_SHADOWS
        ShadowMap shadowMap = viewData.GetShadowMap(light.ShadowMapIndex);
        if (shadowMap.HasShadowMap())
        {
            if (light.Type == 1)
                lighting += EvaluatePointLight_PCSS(surface, light, shadowMap, blockerSmp, pcssShadowSmp);
            else
                lighting += EvaluateSpotLight_PCSS(surface, light, shadowMap, blockerSmp, pcssShadowSmp);
            continue;
        }
#endif

        if (light.Type == 1)
            lighting += EvaluatePointLight(surface, light);
        else
            lighting += EvaluateSpotLight(surface, light);
    }

    float3 fragColor = lighting.xyz + surface.Emissive * material.EmissiveColor.rgb;

#if USE_SDF_SHADOWS
    float shadow = 1.0;
    float k = 32.0;
    for (int i = 0; i < sceneData.GetNumLights(); i++)
    {
        Light light = sceneData.GetLight(i);
        if (light.Type == 0)
        {
            float NoL = saturate(dot(normalize(pixelInput.normal), -light.Direction));
            for (int m = 0; m < sceneData.GetNumModels(); m++)
            {
                ModelData model = sceneData.GetModelData(m);
                if (model.SDFTextureIndex < 0)
                    continue;

                float3 boundMin = model.SDFBoundsMin.xyz;
                float3 boundSize = model.SDFBoundsSize.xyz;

                float3 originW = pixelInput.fragPos + pixelInput.normal * EPSILON;
                float3 originM = mul(model.InverseModelMatrix, float4(originW, 1.0)).xyz;
                float3 dirM = normalize(mul(model.InverseModelMatrix, float4(-light.Direction, 0.0)).xyz);

                float margin = ShadowPenumbraMarginDirectional(originM, boundMin, boundSize, k);
                float2 tNF = RayAABBIntersection(originM, dirM, boundMin - margin, boundMin + boundSize + margin);

                bool isSelf = (m == resources.modelIndex);

                float fragmentDistanceToModel = SampleSDF(model.SDFTextureIndex, resources.sdfSamplerIndex, originM, boundMin, boundSize);

                bool startsInContact = isSelf || fragmentDistanceToModel < 0.05;
                float contactSkip = startsInContact ? 0.05 / max(NoL, 0.1) : 0.0;

                float minT = max(tNF.x, contactSkip);
                float maxT = tNF.y;

                if (minT >= maxT)
                    continue;

                float s = SoftShadowDirectional(originM, dirM, boundMin, boundSize, model.SDFTextureIndex, resources.sdfSamplerIndex, minT, maxT, k);

                if (isSelf)
                    s = lerp(1.0, s, smoothstep(0.0, 0.25, NoL));

                shadow *= s;
                if (shadow <= EPSILON)
                    break;
            }
        }

    }
    fragColor = lerp(ambientLighting + surface.Emissive * material.EmissiveColor.rgb, fragColor, shadow);
#endif

#ifdef OUTPUT_ALBEDO
    return float4(surface.Albedo.rgb, surface.Albedo.w);
#endif
#ifdef OUTPUT_NORMAL
    return float4(surface.Normal * 0.5 + 0.5, 1.0);
#endif
#ifdef OUTPUT_DEPTH
    return float4(pixelInput.fragPos.z, pixelInput.fragPos.z, pixelInput.fragPos.z, 1.0);
#endif
#ifdef OUTPUT_TANGENT
    return float4(normalize(pixelInput.tangent.xyz) * 0.5 + 0.5, 1.0);
#endif
#ifdef OUTPUT_EMISSION
    return float4(surface.Emissive * material.EmissiveColor.rgb, 1.0);
#endif
#ifdef OUTPUT_ROUGHNESS
    return float4(surface.Roughness, surface.Roughness, surface.Roughness, 1.0);
#endif
#ifdef OUTPUT_METALLIC
    return float4(surface.Metallic, surface.Metallic, surface.Metallic, 1.0);
#endif
#ifdef OUTPUT_UV
    return float4(pixelInput.texCoord, 0.0, 1.0);
#endif
#ifdef OUTPUT_LIT
    return float4(fragColor, surface.Albedo.w);
#endif

    return float4(0.0, 0.0, 0.0, 1.0);
}
