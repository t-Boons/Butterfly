#pragma once
#include "Core/Common.hpp"
#include "Renderer/GPUStructs.hpp"
#include "Renderer/Material.hpp"
#include "Renderer/DebugRenderer.hpp"


namespace Butterfly
{
    class MeshObject;
    class LightObject;
    class SceneData;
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

    private:
        SceneData& m_sceneData;
    };

    class IScene
    {
    public:
        virtual void Gather(SceneBuilder &builder) const = 0;
        virtual ~IScene() = default;
    };

	class Level;
	class LevelScene : public IScene
    {
    public:
        LevelScene(Level& level);

        void Gather(SceneBuilder &builder) const override;
    private:
        Level& m_level;
    };


    struct SceneData
	{
		SceneData(D3D12Device& device);

		std::vector<MeshObject> Objects;
		std::vector<LightObject> Lights;
		std::vector<DebugRenderer::DebugLine> DebugLines;
        EnviromentObject EnviromentSource;
        bool IsEnviromentDirty = false;
        
        struct EnviromentMap
        {
            RefPtr<Texture> Sky;
            RefPtr<Texture> Irradiance;
            RefPtr<Texture> Prefilter;
        };
        
        EnviromentMap Enviroment{};

		struct Frame
		{
			RefPtr<MaterialLibrary> Materials;
			RefPtr<TypedStructuredBuffer<GPUStructs::Light>> LightDataBuffer;
			RefPtr<TypedStructuredBuffer<GPUStructs::Model>> ModelDataBuffer;
			RefPtr<TypedStructuredBuffer<GPUStructs::Mesh>> MeshDataBuffer;
			RefPtr<TypedStructuredBuffer<GPUStructs::DebugLine>> DebugLineBuffer;
		};

		PerFrame<Frame> Frames;
		uint32_t FrameIndex = 0;


		const MaterialLibrary& GetMaterialLibrary() const { return *Frames.Get(FrameIndex).Materials; }
		const TypedStructuredBuffer<GPUStructs::Light>& GetLightDataBuffer() const { return *Frames.Get(FrameIndex).LightDataBuffer; }
		const TypedStructuredBuffer<GPUStructs::Model>& GetModelDataBuffer() const { return *Frames.Get(FrameIndex).ModelDataBuffer; }
		const TypedStructuredBuffer<GPUStructs::Mesh>& GetMeshDataBuffer() const { return *Frames.Get(FrameIndex).MeshDataBuffer; }
	};
}