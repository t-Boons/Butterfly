#include "Renderer/Scene.hpp"
#include "Core/Application.hpp"
#include "Level/Level.hpp"
#include "Asset/AssetManager.hpp"
#include "Level/Registry/TransformComponent.hpp"
#include "Level/Registry/MeshRendererComponent.hpp"
#include "Level/Registry/LightComponent.hpp"

namespace Butterfly
{
    SceneBuilder::SceneBuilder(SceneData &sceneData)
        : m_sceneData(sceneData)
    {
    }

    void SceneBuilder::AddObject(const MeshObject &object)
    {
        m_sceneData.Objects.push_back(object);
    }

    void SceneBuilder::AddLight(const LightObject &light)
    {
        m_sceneData.Lights.push_back(light);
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
    }
}