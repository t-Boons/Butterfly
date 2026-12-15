#pragma once
#include "Core/Common.hpp"
#include "Renderer/DebugRenderer.hpp"
#include "Renderer/GPUStructs.hpp"
#include "Renderer/SceneProxy.hpp"
#include "Renderer/Material.hpp"

#include "Renderer/FrustumCulling.hpp"
#include "Renderer/ShadowMap.hpp"

namespace Butterfly
{
    class GraphBuilder;
    struct SceneData;
    class SkyEnviromentMap;
    class LightComponent;
	class D3D12Device;

	class SceneBuilder
    {
    public:
        SceneBuilder(SceneData& sceneData);
        void AddObject(const ModelProxy& object);
		void AddLight(const LightProxy& light);
        void SetEnviroment(const EnviromentProxy& component);
        void AddReflectionProbe(const ReflectionProbeProxy& probe);

    private:
        SceneData& m_sceneData;
    };

    class IScene
    {
    public:
        virtual void Gather(SceneBuilder &builder) const = 0;
        virtual const std::string& GetName() const = 0;
        virtual ~IScene() = default;
    };

	class Level;
	class LevelScene : public IScene
    {
    public:
        LevelScene(Level& level);

        void Gather(SceneBuilder &builder) const override;
        const std::string& GetName() const override;
    private:
        Level& m_level;
    };


    struct SceneData
	{
		SceneData();

		std::vector<LightProxy> Lights;
        std::vector<ReflectionProbeProxy> ReflectionProbes;
        EnviromentProxy EnviromentSource{};
        bool IsEnviromentDirty = false;

        FrustumCuller RenderObjectCuller;
        SceneDataShadows Shadows;
        
        struct SkyEnviromentMap
        {
            glm::vec4 SkyColor = glm::vec4{ 0.00f, 0.06f, 0.11f, 1.0f };
            ScopePtr<Texture> Color;
            ScopePtr<Texture> Irradiance;
            ScopePtr<Texture> Prefilter;
        };

        SkyEnviromentMap SkyEnviroment{};

        struct ReflectionProbeMap
        {
            ScopePtr<Texture> Color;
            ScopePtr<Texture> Depth;
            ScopePtr<Texture> Irradiance;
            ScopePtr<Texture> Prefilter;
            ReflectionProbeShadows Shadows;
            glm::vec3 CapturePosition{};
            bool NeedsCapture = true;
            uint64_t CurrentFrame = 0;
        };

        std::unordered_map<UUID, ReflectionProbeMap> ReflectionProbeMapCache;

		struct Frame
		{
            ScopePtr<TypedConstantBuffer<GPUStructs::SceneData>> SceneDataBuffer;

			ScopePtr<MaterialLibrary> Materials;
			ScopePtr<TypedStructuredBuffer<GPUStructs::Light>> LightDataBuffer;
			ScopePtr<TypedStructuredBuffer<GPUStructs::ReflectionProbe>> ReflectionProbeBuffer;
			ScopePtr<TypedStructuredBuffer<GPUStructs::DebugLine>> DebugLineBuffer;
		};

		PerFrame<Frame> Frames;
		uint32_t FrameIndex = 0;

		const TypedConstantBuffer<GPUStructs::SceneData>& GetSceneDataBuffer() const { return *Frames.Get(FrameIndex).SceneDataBuffer; }
		const MaterialLibrary& GetMaterialLibrary() const { return *Frames.Get(FrameIndex).Materials; }
		const TypedStructuredBuffer<GPUStructs::Light>& GetLightDataBuffer() const { return *Frames.Get(FrameIndex).LightDataBuffer; }
		const TypedStructuredBuffer<GPUStructs::ReflectionProbe>& GetReflectionProbeBuffer() const { return *Frames.Get(FrameIndex).ReflectionProbeBuffer; }
		const TypedStructuredBuffer<GPUStructs::DebugLine>& GetDebugLineBuffer() const { return *Frames.Get(FrameIndex).DebugLineBuffer; }
	};

    void RenderScene(GraphBuilder& builder, SceneData& data);
    void UpdateScene(const IScene* scene, SceneData& data, uint32_t frameIndex, GraphBuilder& builder);
}
