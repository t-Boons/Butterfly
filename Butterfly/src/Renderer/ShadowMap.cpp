#include "Renderer/ShadowMap.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Level/Registry/TransformComponent.hpp"

#include "Renderer/Scene.hpp"
#include "Renderer/View.hpp"

namespace Butterfly
{
	namespace Utils
	{
		TextureDesc ShadowMapTextureDesc(uint32_t resolution, const std::string& name, LightType type)
		{
			TextureDesc desc;
			desc.Width = resolution;
			desc.Height = resolution;
			desc.Format = DXGI_FORMAT_D32_FLOAT;
			desc.ViewTypes = TextureDesc::ViewType::DepthStencilable | TextureDesc::ViewType::ShaderResource;
			desc.DebugName = name;

			if (type == LightType::Directional)
			{
				desc.ArraySize = MAX_CASCADES;
			}

			if (type == LightType::Point)
			{
				desc.ArraySize = CUBEMAP_SLICES;
			}

			if (type == LightType::Spot)
			{
				desc.ArraySize = 1;
			}

			return desc;
		}

		int GetShadowMapTextureView(const UUID& lightID, Texture& texture,LightType type)
		{
			switch(type)
			{
				case LightType::Directional:
					return texture.GetSRV(SRVTextureViewInfo::Texture2DArray()).GetViewIndex();
				case LightType::Point:
					return texture.GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex();
				case LightType::Spot:
					return texture.GetSRV(SRVTextureViewInfo::Texture2D()).GetViewIndex();
				default:
					return -1;
			}
		}

		std::array<glm::vec3, 8> GetFrustumCorners(const glm::mat4& viewProjection)
		{
			const glm::mat4 inverseViewProjection = glm::inverse(viewProjection);
			std::array<glm::vec3, 8> out;

			int index = 0;
			for (float z : { 0.0f, 1.0f }) for (float y : { -1.0f, 1.0f }) for (float x : { -1.0f, 1.0f })
			{
				glm::vec4 corner = inverseViewProjection * glm::vec4(x, y, z, 1.0f);
				out[index++] = glm::vec3(corner) / corner.w;
			}
			return out;
		}

		void GetCascadeSplitDirectionalLight(const std::array<float, MAX_CASCADES>& cascadeSplits, const std::array<glm::vec3, 8>& frustumCorners, float cameraNear, float cameraFar, const glm::vec3& lightDirection, float shadowMapSize, std::array<glm::mat4, CUBEMAP_SLICES>& lightProjections, std::array<float, MAX_CASCADES>& texelSizes)
		{
			float previousSplit = cameraNear;
			const glm::vec3 direction = glm::normalize(lightDirection);

			glm::vec3 up(0.0f, 1.0f, 0.0f);
			if (glm::abs(glm::dot(direction, up)) > 0.99f)
			{
				up = glm::vec3(0.0f, 0.0f, 1.0f);
			}

			for (uint32_t cascade = 0; cascade < MAX_CASCADES; ++cascade)
			{
				const float splitNear = previousSplit;
				const float splitFar = cascadeSplits[cascade];
				previousSplit = splitFar;

				const float nearT = (splitNear - cameraNear) / (cameraFar - cameraNear);
				const float farT = (splitFar - cameraNear) / (cameraFar - cameraNear);

				std::array<glm::vec3, 8> cascadeCorners;
				for (uint32_t i = 0; i < 4; ++i)
				{
					cascadeCorners[i] = glm::mix(frustumCorners[i], frustumCorners[i + 4], nearT);
					cascadeCorners[i + 4] = glm::mix(frustumCorners[i], frustumCorners[i + 4], farT);
				}

				glm::vec3 center(0.0f);
				for (const glm::vec3& corner : cascadeCorners) center += corner;
				center /= 8.0f;

				float radius = 0.0f;
				for (const glm::vec3& corner : cascadeCorners)
				{
					radius = glm::max(radius, glm::length(corner - center));
				}
				radius = glm::ceil(radius * 16.0f) / 16.0f;

				const float texelSize = (2.0f * radius) / shadowMapSize;
				const glm::mat4 rotView = glm::lookAt(glm::vec3(0.0f), direction, up);

				glm::vec3 centerLS = glm::vec3(rotView * glm::vec4(center, 1.0f));
				centerLS.x = glm::floor(centerLS.x / texelSize) * texelSize;
				centerLS.y = glm::floor(centerLS.y / texelSize) * texelSize;

				center = glm::vec3(glm::inverse(rotView) * glm::vec4(centerLS, 1.0f));

				float farLength = radius * 3.0f;
				const glm::vec3 lightPosition = center - direction * farLength;
				const glm::mat4 lightView = glm::lookAt(lightPosition, center, up);

				const glm::mat4 lightProjection = glm::ortho(-radius, radius, -radius, radius, 0.1f, farLength * 2.0f);
				lightProjections[cascade] = lightProjection * lightView;
				texelSizes[cascade] = texelSize;
			}
		}
	}

	ShadowMapBuffer::ShadowMapBuffer()
	{
		for(uint32_t i = 0; i < NUM_RENDER_BUFFERS; i++)
		{
			TypedStructuredBufferDesc desc;
			desc.NumElements = MAX_SHADOW_MAPS;
			desc.HeapType = HeapType::Upload;
			m_gpuShadowMapsBuffer.Get(i) = MakeScope<TypedStructuredBuffer<GPUStructs::ShadowMap>>(desc);
		}
	}

	void ShadowMapBuffer::Start(uint32_t frameIndex)
	{
		BF_CORE_ASSERT(m_currentFrameIndex == -1, "Start called while another frame is active");

		m_currentFrameIndex = frameIndex;
		m_gpuShadowMapsBuffer.Get(frameIndex)->Clear();
		m_shadowMapCacheIDs.clear();

		for (auto& [key, entry] : m_shadowTextures)
		{
			entry.Used = false;
		}
	}

	void ShadowMapBuffer::End()
	{
		BF_CORE_ASSERT(m_currentFrameIndex != -1, "End called without an active frame");
		m_gpuShadowMapsBuffer.Get(m_currentFrameIndex)->Write();
		m_currentFrameIndex = -1;

		std::erase_if(m_shadowTextures, [](const auto& pair) { return !pair.second.Used; });
	}

	int ShadowMapBuffer::CreateShadowMap(const UUID &lightID, const ShadowMapCreateInfo &info, FrustumCuller& culler)
	{
		BF_CORE_ASSERT(m_currentFrameIndex != -1, "CreateShadowMap called without an active frame");

		if(m_gpuShadowMapsBuffer.Get(m_currentFrameIndex)->Data.size() >= MAX_SHADOW_MAPS)
		{
			BF_CORE_LOG_WARN("GPU CSM Shadow Maps buffer is full");
			return -1;
		}

		GPUStructs::ShadowMap shadow;
		shadow.ShadowMapTextureIndex = FetchShadowMapView(lightID, info);

		if (info.Type == LightType::Directional)
		{
			shadow.NumSlices = info.NumCascades;
			shadow.CascadeSplits = info.CascadeSplits;

			const auto corners = Utils::GetFrustumCorners(info.CamViewProjection);
			Utils::GetCascadeSplitDirectionalLight(info.CascadeSplits, corners, info.CamNear, info.CamFar, info.LightDirection, info.Resolution,
												   shadow.LightViewProjections, shadow.TexelSizes);
		}

		if (info.Type == LightType::Point)
		{
			shadow.NumSlices = CUBEMAP_SLICES;

			std::array<glm::mat4, CUBEMAP_SLICES> shadowViews;
			Utils::GetCubemapViewMatrices(info.LightPosition, shadowViews, 0.1f, info.Range);
			
			const glm::mat4 shadowProj = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, info.Range);
			for (uint32_t face = 0; face < CUBEMAP_SLICES; face++)
			{
				shadow.LightViewProjections[face] = shadowProj * shadowViews[face];
			}
		}

		if (info.Type == LightType::Spot)
		{
			shadow.NumSlices = 1;

			const float halfAngle = glm::acos(glm::clamp(info.OuterConeAngleCos, -1.0f, 1.0f));
			const float fov = glm::clamp(2.0f * halfAngle, glm::radians(0.1f), glm::radians(175.0f));
			const glm::mat4 shadowProj = glm::perspective(fov, 1.0f, 0.1f, info.Range);
			shadow.LightViewProjections[0] = shadowProj * glm::lookAt(info.LightPosition, info.LightPosition + info.LightDirection, glm::vec3(0.0f, 1.0f, 0.0f));
		}


		auto it = m_shadowTextures.find(lightID);
		for(uint32_t slice = 0; slice < shadow.NumSlices; ++slice)
		{
			culler.SetCullingFrustum(shadow.LightViewProjections[slice]);
			CulledRenderProxies culled;
			culler.FetchCulledRenderProxies(culled);
			it->second.CulledProxies[slice] = std::move(culled);
		}

		auto &gpuBuffer = m_gpuShadowMapsBuffer.Get(m_currentFrameIndex)->Data;
		gpuBuffer.push_back(shadow);
		m_shadowMapCacheIDs.push_back(lightID);
		return static_cast<uint32_t>(gpuBuffer.size() - 1);
	}

	const CulledRenderProxies& ShadowMapBuffer::GetCulledRenderProxies(uint32_t frameIndex, int shadowMapIndex, int slice) const
	{
		const UUID& id = m_shadowMapCacheIDs[shadowMapIndex];
		const auto it = m_shadowTextures.find(id);
		BF_CORE_ASSERT(it != m_shadowTextures.end(), "Shadow map texture not found for the given ID: %s", id.ToString().c_str());
		return it->second.CulledProxies[slice];
	}

	int ShadowMapBuffer::FetchShadowMapView(const UUID& lightID, const ShadowMapCreateInfo& info)
	{
		auto& entry = m_shadowTextures[lightID];
		if (!entry.ShadowMapTexture || entry.Type != info.Type || entry.ShadowMapTexture->GetWidth() != info.Resolution)
		{
			TextureDesc desc = Utils::ShadowMapTextureDesc(info.Resolution, "ShadowMap: " + lightID.ToString(), info.Type);
			entry.ShadowMapTexture = D3D12Device::CreateTexture(desc);
			entry.Type = info.Type;
		}
		entry.Used = true;
		return Utils::GetShadowMapTextureView(lightID, *entry.ShadowMapTexture, entry.Type);
	}

	const GPUStructs::ShadowMap& ShadowMapBuffer::GetShadowMap(uint32_t frameIndex, int shadowMapIndex) const
	{
		return m_gpuShadowMapsBuffer.Get(frameIndex)->Data[shadowMapIndex];
	}

	int ShadowMapBuffer::GetNumShadowMaps(uint32_t frameIndex) const
	{
		return static_cast<int>(m_gpuShadowMapsBuffer.Get(frameIndex)->Data.size());
	}

	uint32_t ShadowMapBuffer::GetSRVIndex(uint32_t frameIndex) const
	{
		return m_gpuShadowMapsBuffer.Get(frameIndex)->GetSRV().GetViewIndex();
	}

	Texture& ShadowMapBuffer::GetShadowMapTexture(int frameIndex, int shadowMapIndex) const
	{
		const UUID& id = m_shadowMapCacheIDs[shadowMapIndex];

		auto it = m_shadowTextures.find(id);
		BF_CORE_ASSERT(it != m_shadowTextures.end(), "Shadow map texture not found for the given ID: %s", id.ToString().c_str());

		return *it->second.ShadowMapTexture;
	}

	const std::unordered_map<UUID, ShadowMapBuffer::ShadowMapCacheEntry>& ShadowMapBuffer::GetShadowMapEntries() const
	{
		return m_shadowTextures;
	}
}
