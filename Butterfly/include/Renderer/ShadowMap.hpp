#pragma once
#include "Renderer/D3D12/D3D12Buffer.hpp"
#include "Renderer/D3D12/D3D12Texture.hpp"
#include "Renderer/FrustumCulling.hpp"

namespace Butterfly
{
	struct CameraData;
	struct SceneData;

	namespace GPUStructs
	{
		struct ShadowMap
		{
			std::array<glm::mat4, CUBEMAP_SLICES> LightViewProjections;
			std::array<float, MAX_CASCADES> CascadeSplits;
			std::array<float, MAX_CASCADES> TexelSizes;
			int ShadowMapTextureIndex = -1;
			int NumSlices = 0;
			float Resolution = 0.0f;
		};
	}

	class ShadowMapBuffer
	{
	public:
		// The cache owns the returned texture. Use it for the current frame.
		Texture* CreateShadowMap(const UUID& lightID, LightType type, uint32_t resolution, uint64_t frameNumber, uint32_t numCascades = MAX_CASCADES);

	private:
		struct Entry
		{
			ScopePtr<Texture> ShadowMapTexture;
			LightType Type = LightType::Directional;
			uint64_t LastUsedFrame = 0;
		};

		std::unordered_map<UUID, Entry> m_shadowTextures;
		uint64_t m_frameNumber = 0;
	};

	struct ShadowMapDraw
	{
		Texture* DepthTexture = nullptr;
		size_t LightIndex = 0;
		GPUStructs::ShadowMap Data{};
		std::array<CulledRenderProxies, CUBEMAP_SLICES> CulledProxies;
	};

	class SceneDataShadows
	{
	public:
		void Collect(const std::vector<LightProxy>& lights, uint32_t numLights, FrustumCuller& culler, uint32_t frameIndex);
		const std::vector<ShadowMapDraw>& GetDraws() const { return m_draws; }
		const TypedStructuredBuffer<GPUStructs::ShadowMap>& GetBuffer(uint32_t frameIndex) const { return *m_buffers.Get(frameIndex); }

	private:
		ShadowMapBuffer m_textures;
		std::vector<ShadowMapDraw> m_draws;
		PerFrame<ScopePtr<TypedStructuredBuffer<GPUStructs::ShadowMap>>> m_buffers;
		uint64_t m_frameNumber = 0;
	};

	class ViewDataShadows
	{
	public:
		void Collect(SceneData& scene, const CameraData& camera);
		const std::vector<ShadowMapDraw>& GetDraws() const { return m_draws; }
		const TypedStructuredBuffer<GPUStructs::ShadowMap>& GetBuffer(uint32_t frameIndex) const { return *m_buffers.Get(frameIndex); }

	private:
		ShadowMapBuffer m_textures;
		std::vector<ShadowMapDraw> m_draws;
		PerFrame<ScopePtr<TypedStructuredBuffer<GPUStructs::ShadowMap>>> m_buffers;
		uint64_t m_frameNumber = 0;
	};

	class ReflectionProbeShadows
	{
	public:
		void Collect(SceneData& scene, const ReflectionProbeProxy& probe);
		const std::vector<ShadowMapDraw>& GetDraws() const { return m_draws; }
		const TypedStructuredBuffer<GPUStructs::ShadowMap>& GetBuffer(uint32_t frameIndex) const { return *m_buffers.Get(frameIndex); }

	private:
		ShadowMapBuffer m_textures;
		std::vector<ShadowMapDraw> m_draws;
		PerFrame<ScopePtr<TypedStructuredBuffer<GPUStructs::ShadowMap>>> m_buffers;
		uint64_t m_frameNumber = 0;
	};
}
