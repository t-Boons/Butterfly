#include "Renderer/Scene.hpp"
#include "Core/Application.hpp"
#include "Level/Level.hpp"
#include "Asset/AssetManager.hpp"

#include "Level/Registry/TransformComponent.hpp"
#include "Level/Registry/MeshRendererComponent.hpp"
#include "Level/Registry/LightComponent.hpp"
#include "Level/Registry/SkyboxComponent.hpp"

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

    LevelScene::LevelScene(Level &level)
        : m_level(level)
    {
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

        for (const auto &[entity, lightComponent, transform] : Application::Get().GetLevel().GetEntityRegistry().view<LightComponent, TransformComponent>().each())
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

            builder.AddLight(light);
        }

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
            break;
        }
    }

    SceneData::SceneData(D3D12Device& device)
    {
        TypedStructuredBufferDesc desc;
        desc.HeapType = HeapType::Upload;

        desc.NumElements = 16;
        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            Frames.Get(i).LightDataBuffer = MakeRef<TypedStructuredBuffer<GPUStructs::Light>>(device, desc);
        }

        desc.NumElements = 512;
        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            Frames.Get(i).ModelDataBuffer = MakeRef<TypedStructuredBuffer<GPUStructs::Model>>(device, desc);
            Frames.Get(i).MeshDataBuffer = MakeRef<TypedStructuredBuffer<GPUStructs::Mesh>>(device, desc);
        }
        desc.NumElements = NUM_DEBUG_VERTICES;
        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            Frames.Get(i).DebugLineBuffer = MakeRef<TypedStructuredBuffer<GPUStructs::DebugLine>>(device, desc);
        }

        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            Frames.Get(i).Materials = MakeRef<MaterialLibrary>(device);
        }
    }
}