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

namespace Butterfly
{
    SceneBuilder::SceneBuilder(SceneData& sceneData)
        : m_sceneData(sceneData)
    {
    }

    void SceneBuilder::AddObject(const MeshObject& object)
    {
        m_sceneData.Objects.push_back(object);
    }

    void SceneBuilder::AddLight(const LightObject& light)
    {
        m_sceneData.Lights.push_back(light);
    }

    void SceneBuilder::SetEnviroment(const EnviromentObject& object)
    {
        m_sceneData.IsEnviromentDirty = m_sceneData.EnviromentSource != object;
        m_sceneData.EnviromentSource = object;
    }

    void SceneBuilder::AddReflectionProbe(const ReflectionProbeObject& probe)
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

            MeshObject object;
            object.Mesh = mesh;
            object.Entity = entity;
            object.Transform = transform.GetWorldMatrix();

            builder.AddObject(object);
        }

        for (const auto &[entity, lightComponent, transform, idComponent] : Application::Get().GetLevel().GetEntityRegistry().view<LightComponent, TransformComponent, IDComponent>().each())
        {
            LightObject light;
            light.Type = static_cast<uint32_t>(lightComponent.GetType());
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
            EnviromentObject env{};

            env.Type = EnviromentObject::Source::None;
            switch(skybox.GetType())
            {
                case SkyboxType::HDRI:
                    env.Type = EnviromentObject::Source::HDRI;
                    break;
                case SkyboxType::Cubemap:
                    env.Type = EnviromentObject::Source::Cubemap;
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
            EnviromentObject env{};
            env.Type = EnviromentObject::Source::None;
            builder.SetEnviroment(env);
        }

        for (const auto &[entity, reflectionProbe, transform, idComponent] : Application::Get().GetLevel().GetEntityRegistry().view<ReflectionProbeComponent, TransformComponent, IDComponent>().each())
        {
            ReflectionProbeObject probe;

            const glm::vec3 probeCenter = transform.GetPosition();
            const glm::vec3 extent = glm::max(glm::abs(transform.GetScale()), glm::vec3(0.0001f));

            probe.WorldBounds = AABB{ probeCenter - extent * 0.5f, probeCenter + extent * 0.5f };
            probe.Center = probeCenter;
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
            Frames.Get(i).LightDataBuffer = MakeScope<TypedStructuredBuffer<GPUStructs::Light>>(desc);
            Frames.Get(i).ReflectionProbeBuffer = MakeScope<TypedStructuredBuffer<GPUStructs::ReflectionProbe>>(desc);
        }

        desc.NumElements = 512;
        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            Frames.Get(i).ModelDataBuffer = MakeScope<TypedStructuredBuffer<GPUStructs::Model>>(desc);
            Frames.Get(i).MeshDataBuffer = MakeScope<TypedStructuredBuffer<GPUStructs::Mesh>>(desc);
        }
        desc.NumElements = NUM_DEBUG_VERTICES;
        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            Frames.Get(i).DebugLineBuffer = MakeScope<TypedStructuredBuffer<GPUStructs::DebugLine>>(desc);
            Frames.Get(i).Materials = MakeScope<MaterialLibrary>();
        }
    }
}
