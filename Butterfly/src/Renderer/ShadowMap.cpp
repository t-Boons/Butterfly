#include "Renderer/ShadowMap.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/Scene.hpp"
#include "Renderer/View.hpp"

namespace Butterfly
{
	namespace
	{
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

		void FitDirectionalCascade(const std::array<glm::vec3, 8>& corners, const LightProxy& light, glm::mat4& viewProjection, float& texelSize)
		{
			const glm::vec3 direction = glm::normalize(light.Direction);
			glm::vec3 up(0.0f, 1.0f, 0.0f);
			if (glm::abs(glm::dot(direction, up)) > 0.99f)
			{
				up = glm::vec3(0.0f, 0.0f, 1.0f);
			}

			glm::vec3 center(0.0f);
			for (const glm::vec3& corner : corners) center += corner;
			center /= 8.0f;

			float radius = 0.0f;
			for (const glm::vec3& corner : corners)
			{
				radius = glm::max(radius, glm::length(corner - center));
			}
			radius = glm::ceil(radius * 16.0f) / 16.0f;

			texelSize = (2.0f * radius) / light.ShadowResolution;
			const glm::mat4 rotView = glm::lookAt(glm::vec3(0.0f), direction, up);

			glm::vec3 centerLS = glm::vec3(rotView * glm::vec4(center, 1.0f));
			centerLS.x = glm::floor(centerLS.x / texelSize) * texelSize;
			centerLS.y = glm::floor(centerLS.y / texelSize) * texelSize;

			center = glm::vec3(glm::inverse(rotView) * glm::vec4(centerLS, 1.0f));

			const float farLength = radius * 3.0f;
			const glm::vec3 lightPosition = center - direction * farLength;
			const glm::mat4 lightView = glm::lookAt(lightPosition, center, up);

			const glm::mat4 lightProjection = glm::ortho(-radius, radius, -radius, radius, 0.1f, farLength * 2.0f);
			viewProjection = lightProjection * lightView;
		}

		GPUStructs::ShadowMap BuildViewShadow(const LightProxy& light, const CameraData& camera, Texture& texture)
		{
			GPUStructs::ShadowMap shadow{};
			shadow.NumSlices = std::clamp(light.NumCascades, 1, MAX_CASCADES);
			shadow.CascadeSplits = light.CascadeSplits;
			shadow.ShadowMapTextureIndex = texture.GetSRV(SRVTextureViewInfo::Texture2DArray()).GetViewIndex();
			shadow.Resolution = static_cast<float>(light.ShadowResolution);

			const auto corners = GetFrustumCorners(camera.ViewProjection);
			float previousSplit = camera.Near;
			for (int cascade = 0; cascade < shadow.NumSlices; ++cascade)
			{
				const float split = shadow.CascadeSplits[cascade];
				const float nearT = (previousSplit - camera.Near) / (camera.Far - camera.Near);
				const float farT = (split - camera.Near) / (camera.Far - camera.Near);
				previousSplit = split;

				std::array<glm::vec3, 8> cascadeCorners;
				for (size_t i = 0; i < 4; ++i)
				{
					cascadeCorners[i] = glm::mix(corners[i], corners[i + 4], nearT);
					cascadeCorners[i + 4] = glm::mix(corners[i], corners[i + 4], farT);
				}
				FitDirectionalCascade(cascadeCorners, light, shadow.LightViewProjections[cascade], shadow.TexelSizes[cascade]);
			}
			return shadow;
		}

		GPUStructs::ShadowMap BuildProbeShadow(const LightProxy& light, const ReflectionProbeProxy& probe, Texture& texture)
		{
			GPUStructs::ShadowMap shadow{};
			shadow.NumSlices = 1;
			shadow.CascadeSplits[0] = ReflectionProbeProxy::FarPlane;
			shadow.ShadowMapTextureIndex = texture.GetSRV(SRVTextureViewInfo::Texture2DArray()).GetViewIndex();
			shadow.Resolution = static_cast<float>(light.ShadowResolution);

			std::array<glm::vec3, 8> corners;
			size_t index = 0;
			for (float z : { -1.0f, 1.0f })
			{
				for (float y : { -1.0f, 1.0f })
				{
					for (float x : { -1.0f, 1.0f })
					{
						corners[index++] = probe.Position + glm::vec3(x, y, z) * ReflectionProbeProxy::FarPlane;
					}
				}
			}
			FitDirectionalCascade(corners, light, shadow.LightViewProjections[0], shadow.TexelSizes[0]);
			return shadow;
		}

		GPUStructs::ShadowMap BuildPunctualShadow(const LightProxy& light, Texture& texture)
		{
			GPUStructs::ShadowMap shadow{};
			shadow.Resolution = static_cast<float>(light.ShadowResolution);
			if (light.Type == LightType::Point)
			{
				shadow.NumSlices = CUBEMAP_SLICES;
				shadow.ShadowMapTextureIndex = texture.GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex();

				std::array<glm::mat4, CUBEMAP_SLICES> shadowViews;
				Utils::GetCubemapViewMatrices(light.Position, shadowViews, 0.1f, light.Range);

				const glm::mat4 projection = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, light.Range);
				for (uint32_t face = 0; face < CUBEMAP_SLICES; ++face)
				{
					shadow.LightViewProjections[face] = projection * shadowViews[face];
				}
				return shadow;
			}

			shadow.NumSlices = 1;
			shadow.ShadowMapTextureIndex = texture.GetSRV(SRVTextureViewInfo::Texture2D()).GetViewIndex();

			const float halfAngle = glm::acos(glm::clamp(light.OuterConeAngleCos, -1.0f, 1.0f));
			const float fov = glm::clamp(2.0f * halfAngle, glm::radians(0.1f), glm::radians(175.0f));
			const glm::mat4 projection = glm::perspective(fov, 1.0f, 0.1f, light.Range);
			shadow.LightViewProjections[0] = projection * glm::lookAt(light.Position, light.Position + light.Direction, glm::vec3(0.0f, 1.0f, 0.0f));
			return shadow;
		}

		void CullShadowDraw(ShadowMapDraw& draw, FrustumCuller& culler)
		{
			for (int slice = 0; slice < draw.Data.NumSlices; ++slice)
			{
				culler.SetCullingFrustum(draw.Data.LightViewProjections[slice]);
				culler.FetchCulledRenderProxies(draw.CulledProxies[slice]);
			}
		}


		void UploadShadowMaps(ScopePtr<TypedStructuredBuffer<GPUStructs::ShadowMap>>& buffer, uint32_t numLights,
			const std::vector<ShadowMapDraw>& draws, const std::vector<ShadowMapDraw>& sceneDraws = {})
		{
			if (!buffer || buffer->GetNumElements() < numLights)
			{
				TypedStructuredBufferDesc desc;
				desc.NumElements = std::max(numLights, static_cast<uint32_t>(MAX_SHADOW_MAPS));
				desc.HeapType = HeapType::Upload;
				buffer = MakeScope<TypedStructuredBuffer<GPUStructs::ShadowMap>>(desc);
			}

			buffer->Clear();
			buffer->Data.resize(numLights);
			for (const auto& draw : sceneDraws)
			{
				buffer->Data[draw.LightIndex] = draw.Data;
			}
			for (const auto& draw : draws)
			{
				buffer->Data[draw.LightIndex] = draw.Data;
			}
			buffer->Write();
		}
	}

	Texture* ShadowMapBuffer::CreateShadowMap(const UUID& lightID, LightType type, uint32_t resolution, uint64_t frameNumber, uint32_t numCascades)
	{
		if (m_frameNumber != frameNumber)
		{
			// Keep textures requested last frame so the current frame can reuse them.
			for (auto it = m_shadowTextures.begin(); it != m_shadowTextures.end();)
			{
				if (it->second.LastUsedFrame != m_frameNumber)
				{
					it = m_shadowTextures.erase(it);
				}
				else
				{
					++it;
				}
			}
			m_frameNumber = frameNumber;
		}

		uint32_t numSlices = 1;
		switch (type)
		{
			case LightType::Directional: numSlices = numCascades; break;
			case LightType::Point: numSlices = CUBEMAP_SLICES; break;
			case LightType::Spot: break;
		}

		auto& entry = m_shadowTextures[lightID];
		if (!entry.ShadowMapTexture || entry.Type != type || entry.ShadowMapTexture->GetWidth() != resolution
			|| entry.ShadowMapTexture->GetArraySize() != numSlices)
		{
			TextureDesc desc;
			desc.Width = resolution;
			desc.Height = resolution;
			desc.Format = DXGI_FORMAT_D32_FLOAT;
			desc.ViewTypes = TextureDesc::DepthStencilable | TextureDesc::ShaderResource;
			desc.ArraySize = numSlices;
			desc.DebugName = "ShadowMap: " + lightID.ToString();

			entry.ShadowMapTexture = D3D12Device::CreateTexture(desc);
			entry.Type = type;
		}
		entry.LastUsedFrame = frameNumber;
		return entry.ShadowMapTexture.get();
	}

	void SceneDataShadows::Collect(const std::vector<LightProxy>& lights, uint32_t numLights, FrustumCuller& culler, uint32_t frameIndex)
	{
		++m_frameNumber;
		m_draws.clear();
		for (uint32_t lightIndex = 0; lightIndex < numLights; ++lightIndex)
		{
			const auto& light = lights[lightIndex];
			if (!light.CastShadows || light.Type == LightType::Directional)
			{
				continue;
			}

			auto& draw = m_draws.emplace_back();
			draw.LightIndex = lightIndex;
			draw.DepthTexture = m_textures.CreateShadowMap(light.LightEntityID, light.Type, light.ShadowResolution, m_frameNumber);
			draw.Data = BuildPunctualShadow(light, *draw.DepthTexture);
			CullShadowDraw(draw, culler);
		}

		if (m_draws.empty())
		{
			m_textures = {};
		}
		UploadShadowMaps(m_buffers.Get(frameIndex), numLights, m_draws);
	}

	void ViewDataShadows::Collect(SceneData& scene, const CameraData& camera)
	{
		++m_frameNumber;
		m_draws.clear();
		const uint32_t numLights = scene.GetLightDataBuffer().GetNumWritten();
		for (uint32_t lightIndex = 0; lightIndex < numLights; ++lightIndex)
		{
			const auto& light = scene.Lights[lightIndex];
			if (!light.CastShadows || light.Type != LightType::Directional)
			{
				continue;
			}

			auto& draw = m_draws.emplace_back();
			draw.LightIndex = lightIndex;
			draw.DepthTexture = m_textures.CreateShadowMap(light.LightEntityID, light.Type, light.ShadowResolution, m_frameNumber);
			draw.Data = BuildViewShadow(light, camera, *draw.DepthTexture);
			CullShadowDraw(draw, scene.RenderObjectCuller);
		}

		if (m_draws.empty())
		{
			m_textures = {};
		}
		UploadShadowMaps(m_buffers.Get(scene.FrameIndex), numLights, m_draws, scene.Shadows.GetDraws());
	}

	void ReflectionProbeShadows::Collect(SceneData& scene, const ReflectionProbeProxy& probe)
	{
		++m_frameNumber;
		m_draws.clear();
		const uint32_t numLights = scene.GetLightDataBuffer().GetNumWritten();
		for (uint32_t lightIndex = 0; lightIndex < numLights; ++lightIndex)
		{
			const auto& light = scene.Lights[lightIndex];
			if (!light.CastShadows || light.Type != LightType::Directional)
			{
				continue;
			}

			auto& draw = m_draws.emplace_back();
			draw.LightIndex = lightIndex;
			draw.DepthTexture = m_textures.CreateShadowMap(light.LightEntityID, light.Type, light.ShadowResolution, m_frameNumber, 1);
			draw.Data = BuildProbeShadow(light, probe, *draw.DepthTexture);
			CullShadowDraw(draw, scene.RenderObjectCuller);
		}

		if (m_draws.empty())
		{
			m_textures = {};
		}
		UploadShadowMaps(m_buffers.Get(scene.FrameIndex), numLights, m_draws, scene.Shadows.GetDraws());
	}
}
