#pragma once
#include "Core/Common.hpp"
#include "Renderer/DebugRenderer.hpp"
#include "Renderer/GPUStructs.hpp"
#include "Renderer/Material.hpp"


namespace Butterfly
{
    class MeshObject;
    class LightObject;
    struct SceneData;
    class EnviromentMap;
    class EnviromentObject;
    class LightComponent;
	class D3D12Device;

	class SceneBuilder
    {
    public:
        SceneBuilder(SceneData& sceneData);
        void AddObject(const MeshObject& object);
		void AddLight(const LightObject& light);
        void SetEnviroment(const EnviromentObject& component);
        void AddReflectionProbe(const ReflectionProbeObject& probe);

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

		std::vector<MeshObject> Objects;
		std::vector<LightObject> Lights;
        std::vector<ReflectionProbeObject> ReflectionProbes;
        EnviromentObject EnviromentSource{};
        bool IsEnviromentDirty = false;
        
        struct EnviromentMap
        {
            ScopePtr<Texture> Sky;
            ScopePtr<Texture> Irradiance;
            ScopePtr<Texture> Prefilter;
        };
        
        EnviromentMap Enviroment{};

		struct Frame
		{
			ScopePtr<MaterialLibrary> Materials;
			ScopePtr<TypedStructuredBuffer<GPUStructs::Light>> LightDataBuffer;
			ScopePtr<TypedStructuredBuffer<GPUStructs::Model>> ModelDataBuffer;
			ScopePtr<TypedStructuredBuffer<GPUStructs::Mesh>> MeshDataBuffer;
			ScopePtr<TypedStructuredBuffer<GPUStructs::ReflectionProbe>> ReflectionProbeBuffer;
			ScopePtr<TypedStructuredBuffer<GPUStructs::DebugLine>> DebugLineBuffer;
		};

		PerFrame<Frame> Frames;
		uint32_t FrameIndex = 0;

		const MaterialLibrary& GetMaterialLibrary() const { return *Frames.Get(FrameIndex).Materials; }
		const TypedStructuredBuffer<GPUStructs::Light>& GetLightDataBuffer() const { return *Frames.Get(FrameIndex).LightDataBuffer; }
		const TypedStructuredBuffer<GPUStructs::Model>& GetModelDataBuffer() const { return *Frames.Get(FrameIndex).ModelDataBuffer; }
		const TypedStructuredBuffer<GPUStructs::Mesh>& GetMeshDataBuffer() const { return *Frames.Get(FrameIndex).MeshDataBuffer; }
		const TypedStructuredBuffer<GPUStructs::ReflectionProbe>& GetReflectionProbeBuffer() const { return *Frames.Get(FrameIndex).ReflectionProbeBuffer; }
		const TypedStructuredBuffer<GPUStructs::DebugLine>& GetDebugLineBuffer() const { return *Frames.Get(FrameIndex).DebugLineBuffer; }
	};
}
