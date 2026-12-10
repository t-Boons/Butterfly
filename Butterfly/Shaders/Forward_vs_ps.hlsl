#include "Brdf.hlsli"
#include "Sdf.hlsli"
#include "Shadow.hlsli"
#include "Normal.hlsli"
#include "Surface.hlsli"
#include "FrameData.hlsli"
#include "Camera.hlsli"
#include "Model.hlsli"
#include "Light.hlsli"
#include "Ibl.hlsli"
#include "PunctualLight.hlsli"
#include "ReflectionProbe.hlsli"
#include "Aabb.hlsli"

struct BufferIndices
{
    int frameDataIndex;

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
    FrameData frameData = GetFrameData(resources.frameDataIndex);
    CameraData camera = frameData.GetCameraData();
    ModelData model = frameData.GetModelData(resources.modelIndex);

    Mesh mesh = frameData.GetMesh(resources.meshIndex);
    float3 position = mesh.GetPosition(vertexID);
    float3 normal = mesh.GetNormal(vertexID);
    float4 tangent = mesh.GetTangent(vertexID);
    float2 texCoord = mesh.GetUV(vertexID);



    float4 worldPos = mul(model.ModelMatrix, float4(position, 1.0));

    V2P output;
    output.position =  mul(camera.ViewProj, worldPos);
    output.normal = mul((float3x3) model.NormalMatrix, normal);
    output.tangent = float4(mul((float3x3)model.ModelMatrix, tangent.xyz), tangent.w);
    output.texCoord = texCoord;
    output.fragPos = worldPos.xyz;
    return output;
}

float4 PSMain(V2P pixelInput) : SV_TARGET0
{
    ConstantBuffer<FrameData> frameData = ResourceDescriptorHeap[resources.frameDataIndex];

    MaterialData material = frameData.GetMaterial(resources.materialIndex);
    CameraData uniforms = frameData.GetCameraData();

    Surface surface = GetSurface(material, pixelInput.fragPos, pixelInput.position.w, pixelInput.normal, pixelInput.tangent, pixelInput.texCoord, uniforms.Position);

    bool shouldSampleReflectionProbe = false;

    if(frameData.GetNumReflectionProbes() > 0)
        shouldSampleReflectionProbe = true;
    else
        shouldSampleReflectionProbe = false;

    if(shouldSampleReflectionProbe)
    {
        ReflectionProbe probe = frameData.GetReflectionProbe(0);
        if(!IsPointInsideAabb(pixelInput.fragPos, probe.WorldMin, probe.WorldMax))
            shouldSampleReflectionProbe = false;
    }


    float3 lighting;
    if(!shouldSampleReflectionProbe)
    {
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
    }
    else
    {
        ReflectionProbe probe = frameData.GetReflectionProbe(0);
        lighting = EvaluateReflectionProbe(surface, probe, resources.GetBrdfLUTTexture(), resources.GetLinearClampSmp());
    }
    

#ifdef USE_PCSS_SHADOWS
    SamplerComparisonState pcssShadowSmp = resources.GetPCSSShadowSmp();
    SamplerState blockerSmp = resources.GetBlockerSmp();
#endif

    for (int i = 0; i < frameData.GetNumLights(); i++)
    {
        Light light = frameData.GetLight(i);
        if (light.Type == 0) // Directional light
        {
            ShadowMap shadowMap = frameData.GetShadowMap(i);
            if (shadowMap.HasShadowMap())
                lighting += EvaluateDirectionalLight_PCSS(surface, shadowMap, light.Color, light.Direction, resources.GetBlockerSmp(), resources.GetPCSSShadowSmp());
            else
                lighting += EvaluateDirectionalLight(surface, light.Color, light.Direction);
            continue;
        }

        if (light.Type != 1 && light.Type != 2)
            continue;

#ifdef USE_PCSS_SHADOWS
        ShadowMap shadowMap = frameData.GetShadowMap(i);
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
    SamplerState sdfSampler = SamplerDescriptorHeap[resources.sdfSamplerIndex];
    StructuredBuffer<ModelData> modelData = ResourceDescriptorHeap[resources.modelIndex];

    float shadow = 1.0;
    float k = 32.0;
    for (int i = 0; i < resources.numLights; i++)
    {
        if (lights[i].Type == 0)
        {
            Light light = lights[i];

            float NoL = saturate(dot(normalize(pixelInput.normal), -light.Direction));
            for (int m = 0; m < resources.numModels; m++)
            {
                ModelData model = modelData[m];
                if (model.SDFTextureIndex < 0)
                    continue;

                float3 boundMin = model.SDFBoundsMin.xyz;
                float3 boundSize = model.SDFBoundsSize.xyz;

                float3 originW = pixelInput.fragPos + pixelInput.normal * EPSILON;
                float3 originM = mul(model.InverseModelMatrix, float4(originW, 1.0)).xyz;
                float3 dirM = normalize(mul(model.InverseModelMatrix, float4(-light.Direction, 0.0)).xyz);

                float margin = ShadowPenumbraMarginDirectional(originM, boundMin, boundSize, k);
                float2 tNF = RayAABBIntersection(originM, dirM, boundMin - margin, boundMin + boundSize + margin);

                bool isSelf = (m == resources.entityIndex);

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

        fragColor = lerp(ambient * diffuseColor, fragColor, shadow);
    }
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
    return float4(normalize(pixelInput.tangent) * 0.5 + 0.5, 1.0);
#endif
#ifdef OUTPUT_EMISSION
    return float4(surface.Emission.rgb, surface.Emission.w);
#endif
#ifdef OUTPUT_ROUGHNESS
    return float4(surface.Roughness, surface.Roughness, surface.Roughness, 1.0);
#endif
#ifdef OUTPUT_METALLIC
    return float4(surface.Metallic, surface.Metallic, surface.Metallic, 1.0);
#endif
#ifdef OUTPUT_UV
    return float4(surface.UV, 0.0, 1.0);
#endif
#ifdef OUTPUT_LIT
    return float4(fragColor, surface.Albedo.w);
#endif

    return float4(0.0, 0.0, 0.0, 1.0);
}
