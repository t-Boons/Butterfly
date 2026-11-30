#pragma once
#include "Core/Common.hpp"
#include "Renderer/GPUStructs.hpp"
#include "Renderer/Material.hpp"

namespace Butterfly
{
    class MeshObject;
    class LightObject;
    class SceneData;

	class SceneBuilder
    {
    public:
        SceneBuilder(SceneData& sceneData);
        void AddObject(const MeshObject& object);
		void AddLight(const LightObject& light);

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
		SceneData()
		{
			TypedStructuredBufferDesc desc;
			desc.HeapType = HeapType::Upload;
			
			desc.NumElements = 16;
			for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
			{
				Frames.Get(i).LightDataBuffer = MakeRef<TypedStructuredBuffer<GPUStructs::Light>>(desc);
			}

			desc.NumElements = 512;
			for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
			{
				Frames.Get(i).ModelDataBuffer = MakeRef<TypedStructuredBuffer<GPUStructs::Model>>(desc);
				Frames.Get(i).MeshDataBuffer = MakeRef<TypedStructuredBuffer<GPUStructs::Mesh>>(desc);
			}
		}

		void Clear()
		{
			Objects.clear();
			Lights.clear();
			for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
			{
				Frames.Get(i).LightDataBuffer->Clear();
				Frames.Get(i).ModelDataBuffer->Clear();
				Frames.Get(i).MeshDataBuffer->Clear();
			}
		}

		std::vector<MeshObject> Objects;
		std::vector<LightObject> Lights;
		struct Frame
		{
			MaterialLibrary Materials;
			RefPtr<TypedStructuredBuffer<GPUStructs::Light>> LightDataBuffer;
			RefPtr<TypedStructuredBuffer<GPUStructs::Model>> ModelDataBuffer;
			RefPtr<TypedStructuredBuffer<GPUStructs::Mesh>> MeshDataBuffer;
		};

		PerFrame<Frame> Frames;
		uint32_t FrameIndex = 0;

		const MaterialLibrary& GetMaterialLibrary() const { return Frames.Get(FrameIndex).Materials; }
		const TypedStructuredBuffer<GPUStructs::Light>& GetLightDataBuffer() const { return *Frames.Get(FrameIndex).LightDataBuffer; }
		const TypedStructuredBuffer<GPUStructs::Model>& GetModelDataBuffer() const { return *Frames.Get(FrameIndex).ModelDataBuffer; }
		const TypedStructuredBuffer<GPUStructs::Mesh>& GetMeshDataBuffer() const { return *Frames.Get(FrameIndex).MeshDataBuffer; }
	};
}