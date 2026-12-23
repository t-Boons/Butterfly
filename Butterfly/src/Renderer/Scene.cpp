#include "Renderer/Scene.hpp"
#include "Core/Application.hpp"
#include "Level/Level.hpp"
#include "Asset/AssetManager.hpp"

#include "Level/Registry/TransformComponent.hpp"
#include "Level/Registry/MeshRendererComponent.hpp"
#include "Level/Registry/LightComponent.hpp"
#include "Level/Registry/SkyboxComponent.hpp"
#include "Level/Registry/ReflectionProbeComponent.hpp"
#include "Level/Registry/IDComponent.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/FrustumCulling.hpp"
#include "Renderer/Renderer.hpp"
#include "Renderer/RenderPipeline.hpp"

#include <bit>

namespace Butterfly
{
    SceneBuilder::SceneBuilder(SceneData& sceneData)
        : m_sceneData(sceneData)
    {
    }

    void SceneBuilder::AddObject(const ModelProxy& object)
    {
        m_sceneData.RenderObjectCuller.AddModelProxy(object);
    }

    void SceneBuilder::AddLight(const LightProxy& light)
    {
        m_sceneData.Lights.push_back(light);
    }

    void SceneBuilder::SetEnviroment(const EnviromentProxy& object)
    {
        m_sceneData.IsEnviromentDirty = m_sceneData.EnviromentSource != object;
        m_sceneData.EnviromentSource = object;
    }

    void SceneBuilder::AddReflectionProbe(const ReflectionProbeProxy& probe)
    {
        m_sceneData.ReflectionProbes.push_back(probe);
    }

    LevelScene::LevelScene(Level &level)
        : m_level(level)
    {
    }

    const std::string& LevelScene::GetName() const
    {
        return m_level.GetName();
    }

    void LevelScene::Gather(SceneBuilder& builder) const
    {
        BF_PROFILE_EVENT()

        for (auto [entity, transform, meshRenderer] : Application::Get().GetLevel().GetEntityRegistry().view<TransformComponent, MeshRendererComponent>().each())
        {
            if (!meshRenderer.GetMeshHandle())
            {
                continue;
            }

            AssetManager &as = Application::Get().GetAssetManager();
            MeshAsset *mesh = as.Resolve<MeshAsset>(meshRenderer.GetMeshHandle());

            ModelProxy object;
            object.Mesh = mesh;
            object.Entity = entity;
            object.ModelMatrix = transform.GetWorldMatrix();
            object.WorldBounds = mesh->GetBounds().Transform(object.ModelMatrix);
            builder.AddObject(object);
        }

        for (const auto &[entity, lightComponent, transform, idComponent] : Application::Get().GetLevel().GetEntityRegistry().view<LightComponent, TransformComponent, IDComponent>().each())
        {
            LightProxy light;
            light.Type = lightComponent.GetType();
            light.Color = lightComponent.GetColor();
            light.Range = lightComponent.GetRange();
            light.InnerConeAngleCos = glm::cos(glm::radians(lightComponent.GetInnerConeAngle() * 0.5f));
            light.OuterConeAngleCos = glm::cos(glm::radians(lightComponent.GetOuterConeAngle() * 0.5f));
            light.Position = transform.GetPosition();
            light.Direction = transform.GetForward();
            light.CascadeSplits = lightComponent.GetCascadeSplits();
            light.NumCascades = lightComponent.GetNumCascades();
            light.ShadowResolution = lightComponent.GetShadowMapResolution();
            light.CastShadows = lightComponent.GetCastShadows();
            light.LightEntityID = idComponent.EntityUUID;
            
            builder.AddLight(light);
        }

        bool hasSkybox = false;
        for (const auto &[entity, skybox, transform] : Application::Get().GetLevel().GetEntityRegistry().view<SkyboxComponent, TransformComponent>().each())
        {
            EnviromentProxy env{};

            env.Type = EnviromentProxy::Source::None;
            switch(skybox.GetType())
            {
                case SkyboxType::HDRI:
                    env.Type = EnviromentProxy::Source::HDRI;
                    break;
                case SkyboxType::Cubemap:
                    env.Type = EnviromentProxy::Source::Cubemap;
                    break;
            }
            env.HDRI = skybox.GetTextureHandleHDRI();
            env.Faces = skybox.GetTextureHandlesCubemap();

            builder.SetEnviroment(env);
            hasSkybox = true;
            break;
        }

        if (!hasSkybox)
        {
            EnviromentProxy env{};
            env.Type = EnviromentProxy::Source::None;
            builder.SetEnviroment(env);
        }

        for (const auto &[entity, reflectionProbe, transform, idComponent] : Application::Get().GetLevel().GetEntityRegistry().view<ReflectionProbeComponent, TransformComponent, IDComponent>().each())
        {
            ReflectionProbeProxy probe;

            probe.Position = transform.GetPosition();
            const glm::vec3 extent = glm::max(glm::abs(transform.GetScale()), glm::vec3(0.0001f));

            probe.WorldBounds = AABB{ probe.Position - extent * 0.5f, probe.Position + extent * 0.5f };
            probe.Resolution = reflectionProbe.GetResolutionInPixels();
            probe.IsRealtime = reflectionProbe.GetType() == ReflectionProbeType::Realtime;
            probe.ReflectionProbeEntityID = idComponent.EntityUUID;

            builder.AddReflectionProbe(probe);
        }
    }

    SceneData::SceneData()
    {
        TypedStructuredBufferDesc desc;
        desc.HeapType = HeapType::Upload;

        desc.NumElements = 16;
        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            Frames.Get(i).SceneDataBuffer = MakeScope<TypedConstantBuffer<GPUStructs::SceneData>>();
            Frames.Get(i).LightDataBuffer = MakeScope<TypedStructuredBuffer<GPUStructs::Light>>(desc);
            Frames.Get(i).ReflectionProbeBuffer = MakeScope<TypedStructuredBuffer<GPUStructs::ReflectionProbe>>(desc);
        }

        desc.NumElements = NUM_DEBUG_VERTICES;
        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            Frames.Get(i).DebugLineBuffer = MakeScope<TypedStructuredBuffer<GPUStructs::DebugLine>>(desc);
            Frames.Get(i).Materials = MakeScope<MaterialLibrary>();
        }
    }

    static void WriteSceneDataToGPU(SceneData& sceneData, uint32_t frameIndex)
    {
        sceneData.Frames.Get(frameIndex).LightDataBuffer->Clear();
        sceneData.Frames.Get(frameIndex).ReflectionProbeBuffer->Clear();
        sceneData.Frames.Get(frameIndex).DebugLineBuffer->Clear();

        for (size_t lightIndex = 0; lightIndex < sceneData.Lights.size(); ++lightIndex)
        {
            const auto& light = sceneData.Lights[lightIndex];
            GPUStructs::Light lightData;
            lightData.ShadowMapIndex = static_cast<int>(lightIndex);
            lightData.Type = static_cast<uint32_t>(light.Type);
            lightData.Color = light.Color;
            lightData.Position = light.Position;
            lightData.Direction = light.Direction;
            lightData.Range = light.Range;
            lightData.InnerConeAngleCos = light.InnerConeAngleCos;
            lightData.OuterConeAngleCos = light.OuterConeAngleCos;
            sceneData.Frames.Get(frameIndex).LightDataBuffer->Data.push_back(lightData);
        }

        for(const auto& reflectionProbe : sceneData.ReflectionProbes)
        {
            GPUStructs::ReflectionProbe reflectionProbeData;
            const glm::mat4 projection = GetCubemapProjectionMatrix(ReflectionProbeProxy::NearPlane, ReflectionProbeProxy::FarPlane);

            std::array<glm::mat4, 6> viewMatrices;
            GetCubemapViewMatrices(reflectionProbe.Position, viewMatrices, ReflectionProbeProxy::NearPlane, ReflectionProbeProxy::FarPlane);

            for (int i = 0; i < 6; i++)
            {
                reflectionProbeData.ViewProjection[i] = projection * viewMatrices[i];
            }

            reflectionProbeData.Min = reflectionProbe.WorldBounds.Min;
            reflectionProbeData.Max = reflectionProbe.WorldBounds.Max;
            reflectionProbeData.Position = reflectionProbe.Position;

            const UUID& id = reflectionProbe.ReflectionProbeEntityID;

            auto it = sceneData.ReflectionProbeMapCache.find(id);
            if (it == sceneData.ReflectionProbeMapCache.end() || it->second.Color->GetWidth() != reflectionProbe.Resolution)
            {
                SceneData::ReflectionProbeMap newMap;

                TextureDesc desc;
                desc.ArraySize = 6;
                desc.Width = reflectionProbe.Resolution;
                desc.Height = reflectionProbe.Resolution;
                desc.NumMips = 1;
                desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
                desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
                desc.DebugName = "ReflectionProbeColor";

                newMap.Color = D3D12Device::CreateTexture(desc);

                desc.Format = DXGI_FORMAT_D32_FLOAT;
                desc.ViewTypes = TextureDesc::DepthStencilable | TextureDesc::ShaderResource;
                desc.DebugName = "ReflectionProbeDepth";
                newMap.Depth = D3D12Device::CreateTexture(desc);


                desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
                desc.Width = 32;
                desc.Height = 32;
                desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
                desc.DebugName = "ReflectionProbeIrradiance";
                newMap.Irradiance = D3D12Device::CreateTexture(desc);

                desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
                desc.Width = reflectionProbe.Resolution;
                desc.Height = reflectionProbe.Resolution;
                desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
                desc.DebugName = "ReflectionProbePrefilter";
                desc.NumMips = std::min(6, std::bit_width(reflectionProbe.Resolution));
                newMap.Prefilter = D3D12Device::CreateTexture(desc);

                newMap.CurrentFrame = frameIndex;

                it = sceneData.ReflectionProbeMapCache.insert_or_assign(id, std::move(newMap)).first;
            }

            it->second.CurrentFrame = frameIndex;
            reflectionProbeData.ColorTextureIndex = it->second.Color->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex();
            reflectionProbeData.IrradianceTextureIndex = it->second.Irradiance->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex();
            reflectionProbeData.PrefilterTextureIndex = it->second.Prefilter->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex();

            sceneData.Frames.Get(frameIndex).ReflectionProbeBuffer->Data.push_back(reflectionProbeData);
        }

        std::erase_if(sceneData.ReflectionProbeMapCache, [frameIndex](const auto& pair) { return pair.second.CurrentFrame != frameIndex; });

        for(const auto& debugLine : Application::Get().GetRenderer().GetDebugRenderer().GetDebugDrawVertices())
        {
            GPUStructs::DebugLine debugLineData;
            debugLineData.Position = debugLine.Position;
            debugLineData.Color = debugLine.Color;
            sceneData.Frames.Get(frameIndex).DebugLineBuffer->Data.push_back(debugLineData);
        }


        sceneData.Frames.Get(frameIndex).LightDataBuffer->Write();

        auto &SceneDataBuffer = sceneData.Frames.Get(frameIndex).SceneDataBuffer;

        SceneDataBuffer->Data.MeshBuffer = sceneData.RenderObjectCuller.GetMeshDataBufferView(frameIndex);
        SceneDataBuffer->Data.NumMeshes = sceneData.RenderObjectCuller.GetMeshDataBufferNum(frameIndex);

        SceneDataBuffer->Data.ModelBuffer = sceneData.RenderObjectCuller.GetModelDataBufferView(frameIndex);
        SceneDataBuffer->Data.NumModels = sceneData.RenderObjectCuller.GetModelDataBufferNum(frameIndex);

        SceneDataBuffer->Data.LightBuffer = sceneData.Frames.Get(frameIndex).LightDataBuffer->GetSRV().GetViewIndex();
        SceneDataBuffer->Data.NumLights = static_cast<int>(sceneData.Frames.Get(frameIndex).LightDataBuffer->GetNumWritten());

        SceneDataBuffer->Data.MaterialBuffer = sceneData.Frames.Get(frameIndex).Materials->GetMaterialBuffer().GetSRV().GetViewIndex();
        SceneDataBuffer->Data.NumMaterials = static_cast<int>(sceneData.Frames.Get(frameIndex).Materials->GetNumMaterials());

        auto& reflectionProbeBuffer = *sceneData.Frames.Get(frameIndex).ReflectionProbeBuffer;
        reflectionProbeBuffer.Write();
        SceneDataBuffer->Data.ReflectionProbeBuffer = reflectionProbeBuffer.GetSRV().GetViewIndex();
        SceneDataBuffer->Data.NumReflectionProbes = static_cast<int>(reflectionProbeBuffer.GetNumWritten());

        sceneData.Frames.Get(frameIndex).DebugLineBuffer->Write();
        sceneData.Frames.Get(frameIndex).SceneDataBuffer->Write();
    }

    void UpdateScene(const IScene* scene, SceneData& data, uint32_t frameIndex, GraphBuilder& builder)
    {
        data.FrameIndex = frameIndex;

        if(data.IsEnviromentDirty)
        {
            for(auto& [id, probe] : data.ReflectionProbeMapCache)
            {
                probe.NeedsCapture = true;
            }
        }

        data.Lights.clear();
        data.ReflectionProbes.clear();
        SceneBuilder sceneBuilder(data);

        data.RenderObjectCuller.Start(frameIndex);
        scene->Gather(sceneBuilder);
        data.RenderObjectCuller.Write();

        data.Frames.Get(frameIndex).Materials->Validate();


        WriteSceneDataToGPU(data, frameIndex);
        data.Shadows.Collect(data.Lights, data.GetLightDataBuffer().GetNumWritten(), data.RenderObjectCuller, frameIndex);

        Application::Get().GetRenderer().GetDebugRenderer().ClearDebugDrawVertices();

        SkyboxPreperationPass::AddPass(data, builder);
    }

    void RenderScene(GraphBuilder& builder, SceneData& data)
    {
        ShadowMapPass::AddPass(builder, data, data.Shadows.GetDraws(), data.Shadows.GetBuffer(data.FrameIndex).GetSRV(), "Point and Spot Shadows");

        for (uint32_t probeIndex = 0; probeIndex < data.GetReflectionProbeBuffer().GetNumWritten(); ++probeIndex)
        {
            const auto& probe = data.ReflectionProbes[probeIndex];
            auto& probeMap = data.ReflectionProbeMapCache.at(probe.ReflectionProbeEntityID);
            if (!probe.IsRealtime && !probeMap.NeedsCapture && probeMap.CapturePosition == probe.Position)
            {
                continue;
            }

            probeMap.Shadows.Collect(data, probe);
            ShadowMapPass::AddPass(builder, data, probeMap.Shadows.GetDraws(), probeMap.Shadows.GetBuffer(data.FrameIndex).GetSRV(), "Reflection Probe Directional Shadows");

            for (uint32_t face = 0; face < CUBEMAP_SLICES; ++face)
            {
                ReflectionProbePass::AddPass(builder, data, probeIndex, face);
            }
            probeMap.CapturePosition = probe.Position;
            probeMap.NeedsCapture = false;
        }
    }
}
