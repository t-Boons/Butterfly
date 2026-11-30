#include "Renderer/ShadowMap.hpp"
#include "Core/Application.hpp"
#include "Level/Registry/TransformComponent.hpp"
#include "Renderer/RenderIncludes.hpp"
#include "Renderer/Renderer.hpp"

#include "Renderer/Scene.hpp"
#include "Renderer/View.hpp"

namespace Butterfly
{
	namespace Utils
	{
		TextureDesc ShadowMapTextureDesc(int size, const std::string& name, uint32_t type)
		{
			TextureDesc desc;
			desc.Width = size;
			desc.Height = size;
			desc.Format = DXGI_FORMAT_D32_FLOAT;
			desc.ViewTypes = TextureDesc::ViewType::DepthStencilable | TextureDesc::ViewType::ShaderResource;
			desc.DebugName = name;

			if (type == static_cast<uint32_t>(LightType::Directional))
			{
				desc.ArraySize = MAX_CASCADES;
			}

			if (type == static_cast<uint32_t>(LightType::Point))
			{
				desc.ArraySize = CUBEMAP_SLICES;
			}

			if (type == static_cast<uint32_t>(LightType::Spot))
			{
				desc.ArraySize = 1;
			}

			return desc;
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


		void ToGPUShadowMap(const ShadowMap& shadowMap, GPUShadowMap& gpuShadowMap, uint32_t type)
		{
			gpuShadowMap.NumSlices = shadowMap.NumSlices;
			gpuShadowMap.Resolution = shadowMap.Resolution;

			SRVTextureViewInfo srvInfo;
			if (type == static_cast<uint32_t>(LightType::Directional))
			{
				srvInfo.Type = TextureUsage::Texture2DArray;
			}

			if (type == static_cast<uint32_t>(LightType::Point))
			{
				srvInfo.Type = TextureUsage::Cubemap;
			}

			if (type == static_cast<uint32_t>(LightType::Spot))
			{
				srvInfo.Type = TextureUsage::Texture2D;
			}

			gpuShadowMap.ShadowMapTextureIndex = shadowMap.ShadowMapTexture ? shadowMap.ShadowMapTexture->SRV(srvInfo).GetViewIndex() : -1;
			gpuShadowMap.CascadeSplits = shadowMap.CascadeSplits;
			gpuShadowMap.TexelSizes = shadowMap.TexelSizes;
			gpuShadowMap.LightViewProjections = shadowMap.LightViewProjections;
		}
	}

	ShadowMapBuffer::ShadowMapBuffer()
	{
		StructuredBufferDesc desc;
		desc.NumElements = static_cast<uint32_t>(MAX_SHADOW_MAPS);
		desc.Stride = sizeof(GPUShadowMap);
		desc.DebugName = "ShadowMapBuffer";
		desc.HeapType = HeapType::Upload;
		m_gpuShadowMapsBuffer = MakeRef<StructuredBuffer>(desc);
	}

	void ShadowMapBuffer::Update(const CameraData& cam, const SceneData& sceneData)
	{
		BF_PROFILE_EVENT()

		std::vector<uint32_t> lightTypes;
		lightTypes.reserve(MAX_SHADOW_MAPS);
		uint32_t entityIndex = 0;
		for(const auto& light : sceneData.Lights)
		{
			ShadowMap& shadow = m_shadowMaps[entityIndex];
			lightTypes.push_back(light.Type);
			entityIndex++;

			shadow.Resolution = static_cast<float>(light.ShadowResolution);

			if (light.CastShadows)
			{
				if (light.Type == static_cast<uint32_t>(LightType::Directional))
				{
					shadow.NumSlices = light.NumCascades;
					shadow.CascadeSplits = light.CascadeSplits;

					const auto corners = Utils::GetFrustumCorners(cam.ViewProjection);
					Utils::GetCascadeSplitDirectionalLight(light.CascadeSplits, corners, cam.Near, cam.Far, light.Direction, light.ShadowResolution,
						shadow.LightViewProjections, shadow.TexelSizes);

				}
				else if (light.Type == static_cast<uint32_t>(LightType::Point))
				{
					shadow.NumSlices = CUBEMAP_SLICES;

					const glm::mat4 shadowProj = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, light.Range);

					const glm::vec3& p = light.Position;
					shadow.LightViewProjections[0] = shadowProj * glm::lookAt(p, p + glm::vec3(1, 0, 0), glm::vec3(0, 1, 0));
					shadow.LightViewProjections[1] = shadowProj * glm::lookAt(p, p + glm::vec3(-1, 0, 0), glm::vec3(0, 1, 0));
					shadow.LightViewProjections[2] = shadowProj * glm::lookAt(p, p + glm::vec3(0, 1, 0), glm::vec3(0, 0, -1));
					shadow.LightViewProjections[3] = shadowProj * glm::lookAt(p, p + glm::vec3(0, -1, 0), glm::vec3(0, 0, 1));
					shadow.LightViewProjections[4] = shadowProj * glm::lookAt(p, p + glm::vec3(0, 0, 1), glm::vec3(0, 1, 0));
					shadow.LightViewProjections[5] = shadowProj * glm::lookAt(p, p + glm::vec3(0, 0, -1), glm::vec3(0, 1, 0));
				}
				else if (light.Type == static_cast<uint32_t>(LightType::Spot))
				{
					shadow.NumSlices = 1;

					float deg = glm::min(light.OuterConeAngleCos, 175.0f);
					const glm::mat4 shadowProj = glm::perspective(glm::radians(deg), 1.0f, 0.1f, light.Range);
					shadow.LightViewProjections[0] = shadowProj * glm::lookAt(light.Position, light.Position + light.Direction, glm::vec3(0.0f, 1.0f, 0.0f));
				}


				if (!shadow.ShadowMapTexture || shadow.NumSlices != shadow.ShadowMapTexture->ArraySize() || shadow.Resolution != shadow.ShadowMapTexture->Width())
				{
					shadow.ShadowMapTexture = MakeRef<Texture>(Utils::ShadowMapTextureDesc(static_cast<int>(shadow.Resolution), "ShadowMap", light.Type));
				}
			}
			else
			{
				shadow.ShadowMapTexture = nullptr;
				shadow.NumSlices = -1;
				shadow.Resolution = 0.0f;
			}
		}

		// Clear out any remaining shadow maps that are not used.
		for (uint32_t i = entityIndex; i < MAX_SHADOW_MAPS; i++)
		{
			m_shadowMaps[i].NumSlices = -1;
			m_shadowMaps[i].Resolution = 0.0f;
			m_shadowMaps[i].ShadowMapTexture = nullptr;
		}

		for (uint32_t i = 0; i < entityIndex; i++)
		{
			Utils::ToGPUShadowMap(m_shadowMaps[i], m_gpuShadowMaps[i], lightTypes[i]);
		}

		m_gpuShadowMapsBuffer->Write(m_gpuShadowMaps.data(), static_cast<uint32_t>(m_gpuShadowMaps.size() * sizeof(GPUShadowMap)));
	}

	const ShaderResourceView& ShadowMapBuffer::SRV() const
	{
		return m_gpuShadowMapsBuffer->SRV();
	}

}
