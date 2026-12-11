#pragma once
#include "Core/Common.hpp"
#include "Level/Registry/LightComponent.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/FrustumCulling.hpp"

namespace Butterfly
{

	namespace GPUStructs
	{
		struct ShadowMap
		{
			std::array<glm::mat4, CUBEMAP_SLICES> LightViewProjections;
			std::array<float, MAX_CASCADES> CascadeSplits;
			std::array<float, MAX_CASCADES> TexelSizes;
			int ShadowMapTextureIndex = -1;
			int NumSlices = -1;
			float Resolution = 0.0f;
		};
	}

	struct ShadowMapCreateInfo
	{
		UUID CacheID;
		LightType Type = LightType::Directional;
		glm::mat4 CamViewProjection;
		float CamNear;
		float CamFar;
		glm::vec3 LightDirection;
		glm::vec3 LightPosition;
		uint32_t Resolution;

		uint32_t NumCascades;
		std::array<float, MAX_CASCADES> CascadeSplits{0};
		float Range;
		float InnerConeAngleCos;
		float OuterConeAngleCos;
	};

	class ShadowMapBuffer
	{
		public:
			ShadowMapBuffer();

			void Start(uint32_t frameIndex);
			void End();

			int CreateShadowMap(const UUID& lightID, const ShadowMapCreateInfo& info, FrustumCuller& culler);

			int GetNumShadowMaps(uint32_t frameIndex) const;
			uint32_t GetSRVIndex(uint32_t frameIndex) const;
			
			const GPUStructs::ShadowMap& GetShadowMap(uint32_t frameIndex, int shadowMapIndex) const;
			Texture& GetShadowMapTexture(int frameIndex, int shadowMapIndex) const;
			const CulledRenderProxies& GetCulledRenderProxies(uint32_t frameIndex, int shadowMapIndex, int slice) const;

			struct ShadowMapCacheEntry
			{
				bool Used = false;
				LightType Type = LightType::Point;
				ScopePtr<Texture> ShadowMapTexture;
				std::array<CulledRenderProxies, CUBEMAP_SLICES> CulledProxies;
			};

			const std::unordered_map<UUID, ShadowMapCacheEntry>& GetShadowMapEntries() const;
		private:
			int FetchShadowMapView(const UUID& lightID, const ShadowMapCreateInfo& info);

			int m_currentFrameIndex = -1;
			
			PerFrame<ScopePtr<TypedStructuredBuffer<GPUStructs::ShadowMap>>> m_gpuShadowMapsBuffer;
			std::vector<UUID> m_shadowMapCacheIDs;

			std::unordered_map<UUID, ShadowMapCacheEntry> m_shadowTextures;
	};
}
