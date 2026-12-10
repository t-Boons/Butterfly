#pragma once
#include "D3D12Common.hpp"
#include "Math/AABB.hpp"

namespace Butterfly
{
	class D3D12CommandList;
	class Texture;
	class StructuredBuffer;
	class IndexBuffer;
	class D3D12Resource;
	class StagingBuffer;
	class StagingTextureBuffer;

	struct SDFTriangle
	{
		glm::vec3 Vertex0;
		glm::vec3 Vertex1;
		glm::vec3 Vertex2;
	};

	class GraphicsCommands
	{
	public:
		static ScopePtr<Texture> CreateSDF(const std::vector<SDFTriangle>& triangleBuffer, const AABB& bounds, const glm::uvec3& resolution);
		static void Blit(D3D12CommandList& list, Texture& src, Texture& dst, uint32_t srcSlice, uint32_t dstSlice, bool encodeSRGB = false);
		static void CopyTexture(D3D12CommandList& list, Texture& src, Texture& dst, uint32_t srcSlice, uint32_t dstSlice);
		static void GenerateMips(D3D12CommandList& list, Texture& texture, uint32_t face = 0);

		static void CopyStagingBuffer(D3D12CommandList &list, StagingBuffer& staging);
		static void CopyStagingTexture(D3D12CommandList &list, StagingTextureBuffer& staging);

		static void GenerateIrradiance(D3D12CommandList& list,Texture& cubemapAtmosphere, Texture& irradiance, uint32_t size);
		static void GeneratePrefilter(D3D12CommandList& list, Texture& cubemapAtmosphere, Texture& prefilter);

		static void EquirectangularToCubemap(D3D12CommandList& list, Texture& equirectangular, Texture& cubemap);
	};

	class GraphicsHelpers
	{
	public:
		static void SetFullscreenViewportAndRect(D3D12CommandList& list, uint32_t width, uint32_t height);
		static void SetBindlessDescriptorHeapsAndRootSignature(D3D12CommandList& list);
	};
}
