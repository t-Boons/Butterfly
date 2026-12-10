#include "Renderer/D3D12/D3D12GraphicsCommands.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"


namespace Butterfly
{
	ScopePtr<Texture> GraphicsCommands::CreateSDF(const std::vector<SDFTriangle>& triangleBuffer, const AABB& bounds, const glm::uvec3& resolution)
	{
		BF_PROFILE_EVENT()
			
		TextureDesc sdfDesc;
		sdfDesc.Width = resolution.x;
		sdfDesc.Height = resolution.y;
		sdfDesc.Depth = resolution.z;
		sdfDesc.Format = DXGI_FORMAT_R16_FLOAT;
		sdfDesc.ViewTypes = TextureDesc::ViewType::ShaderResource | TextureDesc::ViewType::UnorderedAccess;
		sdfDesc.DebugName = "SDF";
		sdfDesc.Dimension = TextureDimension::Texture3D;
		ScopePtr<Texture> outSDF = D3D12Device::CreateTexture(sdfDesc);

		StructuredBufferDesc triangleBufferDesc;
		triangleBufferDesc.Data = reinterpret_cast<void*>(const_cast<SDFTriangle*>(triangleBuffer.data()));
		triangleBufferDesc.NumElements = static_cast<uint32_t>(triangleBuffer.size());
		triangleBufferDesc.Stride = sizeof(SDFTriangle);
		triangleBufferDesc.DebugName = "SDF Triangles";
		triangleBufferDesc.HeapType = HeapType::Default;
		ScopePtr<StructuredBuffer> triangleBufferGpu = D3D12Device::CreateStructuredBuffer(triangleBufferDesc);

		struct SDFUniformData
		{
			glm::vec3 MinBounds;
			float Padding1;
			glm::vec3 MaxBounds;
			float Padding2;
			glm::uvec3 Resolution;
			uint32_t NumTriangles;
		};

		TypedConstantBuffer<SDFUniformData> sdfUniformBuffer;
		sdfUniformBuffer.Data.MinBounds = bounds.Min;
		sdfUniformBuffer.Data.MaxBounds = bounds.Max;
		sdfUniformBuffer.Data.Resolution = glm::uvec3(outSDF->GetWidth(), outSDF->GetHeight(), outSDF->GetDepth());
		sdfUniformBuffer.Data.NumTriangles = static_cast<uint32_t>(triangleBuffer.size());
		sdfUniformBuffer.Write();

		ScopePtr<D3D12CommandList> list = D3D12Device::CreateCommandList(D3D12_COMMAND_LIST_TYPE_COMPUTE);

		list->StartComputePass("CreateSDF");

		ComputePSOInfo pso;
		pso.ComputeShader = D3D12Device::GetOrCreateShader("CreateSDF_cs.hlsl");

		ShaderVariableBuilder(*list)
			.Add(outSDF->GetUAV(UAVTextureViewInfo::Texture3D()))
			.Add(triangleBufferGpu->GetSRV())
			.Add(sdfUniformBuffer.GetCBV())
			.Submit();

		list->SetComputePSO(pso);

		list->Dispatch((outSDF->GetWidth() + 7) / 8, (outSDF->GetHeight() + 7) / 8, (outSDF->GetDepth() + 7) / 8);

		list->EndComputePass();

		list->Close();
		D3D12Device::Get().GetQueue(QueueType::Compute).ExecuteImmediately(*list);

		return outSDF;
	}

	void GraphicsCommands::Blit(D3D12CommandList& list, Texture& src, Texture& dst, uint32_t srcSlice, uint32_t dstSlice, bool encodeSRGB)
	{
		BF_PROFILE_EVENT()

		list.StartRasterPass("Blit: " + src.GetDebugName() + " -> " + dst.GetDebugName());

		BF_CORE_ASSERT(src.GetViewTypes() & TextureDesc::ViewType::ShaderResource, "Source texture must have the ShaderResource flag set: %s", src.GetDebugName().c_str());
		BF_CORE_ASSERT(dst.GetViewTypes() & TextureDesc::ViewType::RenderTargetable, "Destination texture must have the RenderTargetable flag set: %s", dst.GetDebugName().c_str());
		BF_CORE_ASSERT(srcSlice < src.GetArraySize() && dstSlice < dst.GetArraySize(), "Blit slice index out of bounds.");

		const bool sourceIsArray = src.GetArraySize() > 1;
		auto sourceView = sourceIsArray ? SRVTextureViewInfo::Texture2DArray() : SRVTextureViewInfo::Texture2D();
		sourceView.Mips(0, 1).Slices(srcSlice, 1);
		
		list.SetViewport(RenderViewport::FromTexture(dst));

		GraphicsPSOInfo psoInfo;
		psoInfo.VertexShader = D3D12Device::GetOrCreateShader("Fullscreen_vs.hlsl");

		const char* pixelShader = encodeSRGB ? "BlitToSRGB_ps.hlsl" : "Blit_ps.hlsl";
		psoInfo.PixelShader = sourceIsArray ? D3D12Device::GetOrCreateShader(pixelShader, { { "BLIT_SOURCE_ARRAY" } }) : D3D12Device::GetOrCreateShader(pixelShader);
		psoInfo.DepthStencil.EnableDepth = false;
		psoInfo.Rasterizer.CullMode = D3D12_CULL_MODE_NONE;

		list.SetRenderTargets({ .ColorTargets = { &dst }, .ColorSlice = dstSlice });

		list.SetGraphicsPSO(psoInfo);

		ShaderVariableBuilder(list)
			.Add(src.GetSRV(sourceView))
			.Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearClamp()))
			.Submit();

		list.DrawInstanced(6, 1, 0, 0);

		list.EndRasterPass();
	}

	void GraphicsCommands::CopyTexture(D3D12CommandList& list, Texture& src, Texture& dst, uint32_t srcSlice, uint32_t dstSlice)
	{
		BF_PROFILE_EVENT()

		list.StartCopyPass("Copy Texture: " + src.GetDebugName() + " -> " + dst.GetDebugName());

		BF_CORE_ASSERT(src.GetWidth() == dst.GetWidth() && src.GetHeight() == dst.GetHeight(), "Source and destination textures must have the same dimensions for copying: %s -> %s", src.GetDebugName().c_str(), dst.GetDebugName().c_str());
		BF_CORE_ASSERT(src.GetArraySize() > srcSlice, "Source slice index out of bounds: %s", src.GetDebugName().c_str());
		BF_CORE_ASSERT(dst.GetArraySize() > dstSlice, "Destination slice index out of bounds: %s", dst.GetDebugName().c_str());
		
		src.GetResource().TransitionRange(list, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12SubresourceRange::Slices(srcSlice, 1));
		dst.GetResource().TransitionRange(list, D3D12_RESOURCE_STATE_COPY_DEST, D3D12SubresourceRange::Slices(dstSlice, 1));

		const uint32_t srcSubResource = D3D12CalcSubresource(0, srcSlice, 0, src.GetNumMips(), src.GetArraySize());
		const uint32_t dstSubResource = D3D12CalcSubresource(0, dstSlice, 0, dst.GetNumMips(), dst.GetArraySize());
		const CD3DX12_TEXTURE_COPY_LOCATION dstLocation = CD3DX12_TEXTURE_COPY_LOCATION(dst.GetResource().GetHWResource(), dstSubResource);
		const CD3DX12_TEXTURE_COPY_LOCATION srcLocation = CD3DX12_TEXTURE_COPY_LOCATION(src.GetResource().GetHWResource(), srcSubResource);
		list.GetList()->CopyTextureRegion(&dstLocation, 0, 0, 0, &srcLocation, nullptr);

		list.EndCopyPass();
	}

	void GraphicsCommands::GenerateMips(D3D12CommandList& list, Texture& texture, uint32_t face)
	{
		BF_PROFILE_EVENT()

		list.StartComputePass("Generate Mips: " + texture.GetDebugName());

		ComputePSOInfo psoInfo;
		psoInfo.ComputeShader = D3D12Device::GetOrCreateShader("Mip_cs.hlsl");

		list.SetComputePSO(psoInfo);

		for (uint32_t mip = 1; mip < texture.GetNumMips(); mip++)
		{
			const uint32_t width = std::max(1u, texture.GetWidth() >> mip);
			const uint32_t height = std::max(1u, texture.GetHeight() >> mip);

			ShaderVariableBuilder(list)
				.Add(texture.GetSRV(SRVTextureViewInfo::Texture2DArray().Mips(mip - 1, 1).Slices(face, 1)))
				.Add(texture.GetUAV(UAVTextureViewInfo::Texture2DArray().Mip(mip).Slices(face, 1)))
				.Add(width)
				.Add(height)
				.Submit();

			list.Dispatch((width + 7) / 8, (height + 7) / 8, 1);
		}

		list.EndComputePass();
	}

	void GraphicsCommands::EquirectangularToCubemap(D3D12CommandList& list, Texture& equirectangular, Texture& cubemap)
	{
		BF_PROFILE_EVENT()

		BF_CORE_ASSERT(equirectangular.GetViewTypes() & TextureDesc::ViewType::ShaderResource, "Source texture must have the ShaderResource flag set: %s", equirectangular.GetDebugName().c_str());
		BF_CORE_ASSERT(cubemap.GetViewTypes() & TextureDesc::ViewType::UnorderedAccess, "Destination texture must have the RenderTargetable flag set: %s", cubemap.GetDebugName().c_str());
		BF_CORE_ASSERT(cubemap.GetHeight() == cubemap.GetWidth(), "Cubemap texture must be square: %s", cubemap.GetDebugName().c_str());
		BF_CORE_ASSERT(cubemap.GetHeight() == equirectangular.GetHeight(), "Cubemap texture must have the same height as the equirectangular texture: %s -> %s", equirectangular.GetDebugName().c_str(), cubemap.GetDebugName().c_str());

		list.StartComputePass("EquirectangularToCubemap");

		const uint32_t cubemapSize = cubemap.GetHeight();
		ComputePSOInfo pso;
		pso.ComputeShader = D3D12Device::GetOrCreateShader("EquirectangularToCubemap_cs.hlsl");


		D3D12Sampler& smp = D3D12Device::GetOrCreateSampler(SamplerDesc::LinearWrap());
		ShaderVariableBuilder(list)
			.Add(equirectangular.GetSRV(SRVTextureViewInfo::Texture2D()))
			.Add(cubemap.GetUAV(UAVTextureViewInfo::Texture2DArray()))
			.Add(smp)
			.Add(cubemap.GetHeight())
			.Submit();

		list.SetComputePSO(pso);
		const uint32_t groupsX = (cubemapSize + 7) / 8;
		const uint32_t groupsY = (cubemapSize + 7) / 8;
		list.Dispatch(groupsX, groupsY, 6);

		list.EndComputePass();
	}

	void GraphicsCommands::CopyStagingBuffer(D3D12CommandList &list, StagingBuffer& staging)
	{
		BF_PROFILE_EVENT();

		list.StartCopyPass("Copy Staging Buffer");

		StructuredBuffer& destination = staging.GetDestination();

		destination.GetResource().TransitionAll(list, D3D12_RESOURCE_STATE_COPY_DEST);
		list.GetList()->CopyBufferRegion(destination.GetHWResource(), 0, staging.GetResource().GetHWResource(), 0, staging.GetResource().GetHWResource()->GetDesc().Width);
		destination.GetResource().TransitionAll(list, D3D12_RESOURCE_STATE_GENERIC_READ);

		list.EndCopyPass();
	}

	void GraphicsCommands::CopyStagingTexture(D3D12CommandList &list, StagingTextureBuffer &staging)
	{
		BF_PROFILE_EVENT();

		list.StartCopyPass("Copy Staging Texture");

		Texture& destination = staging.GetDestination();

		const D3D12_RESOURCE_DESC desc = destination.GetResource().GetHWResource()->GetDesc();
		const auto &footprint = staging.GetFootprint();

		const uint32_t arraySlice = staging.GetDestinationArraySlice();

		BF_CORE_ASSERT(desc.Width == footprint.Footprint.Width &&
					   desc.Height == footprint.Footprint.Height &&
					   desc.Format == footprint.Footprint.Format, "Staging doesn't match destination");

		destination.GetResource().TransitionAll(list, D3D12_RESOURCE_STATE_COPY_DEST);

		D3D12_TEXTURE_COPY_LOCATION src{};
		src.pResource = staging.GetResource().GetHWResource();
		src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
		src.PlacedFootprint = footprint;

		D3D12_TEXTURE_COPY_LOCATION dst{};
		dst.pResource = destination.GetResource().GetHWResource();
		dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
		dst.SubresourceIndex = D3D12CalcSubresource(0, arraySlice, 0, desc.MipLevels, desc.DepthOrArraySize);

		list.GetList()->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);

		list.EndCopyPass();
		
		if(staging.GetGenerateMips())
		{
			GraphicsCommands::GenerateMips(list, destination);
		}

		destination.GetResource().TransitionAll(list, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	}

	void GraphicsCommands::GenerateIrradiance(D3D12CommandList &list, Texture &cubemapAtmosphere, Texture &irradiance, uint32_t size)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(size == irradiance.GetWidth(), "Irradiance size must be equal to the specified size: %d", size);
		BF_CORE_ASSERT(size == irradiance.GetHeight(), "Irradiance size must be equal to the specified size: %d", size);
		BF_CORE_ASSERT(cubemapAtmosphere.GetArraySize() == irradiance.GetArraySize(), "Source and destination textures must have the same dimensions: %s -> %s", cubemapAtmosphere.GetDebugName().c_str(), irradiance.GetDebugName().c_str());
		BF_CORE_ASSERT(cubemapAtmosphere.GetViewTypes() & TextureDesc::ViewType::ShaderResource, "Source texture must have the ShaderResource flag set: %s", cubemapAtmosphere.GetDebugName().c_str());
		BF_CORE_ASSERT(irradiance.GetViewTypes() & TextureDesc::ViewType::UnorderedAccess, "Destination texture must have the UnorderedAccess flag set: %s", irradiance.GetDebugName().c_str());

		list.StartComputePass("GenerateIrradiance: " + cubemapAtmosphere.GetDebugName() + " -> " + irradiance.GetDebugName());

		ComputePSOInfo psoInfo;
		psoInfo.ComputeShader = D3D12Device::GetOrCreateShader("Irradiance_cs.hlsl");

		list.SetComputePSO(psoInfo);

		ShaderVariableBuilder(list)
			.Add(cubemapAtmosphere.GetSRV(SRVTextureViewInfo::Cubemap()))
			.Add(irradiance.GetUAV(UAVTextureViewInfo::Texture2DArray()))
			.Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearClamp()))
			.Submit();

		list.Dispatch((size + 7) / 8, (size + 7) / 8, 6);

		irradiance.GetResource().TransitionAll(list, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

		list.EndComputePass();
	}

	void GraphicsCommands::GeneratePrefilter(D3D12CommandList& list, Texture& cubemapAtmosphere, Texture& prefilter)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(prefilter.GetWidth() == prefilter.GetHeight(), "Prefilter faces must be square: %s", prefilter.GetDebugName().c_str());
		BF_CORE_ASSERT(prefilter.GetArraySize() == 6, "Prefilter must be a cubemap (6 slices): %s", prefilter.GetDebugName().c_str());
		BF_CORE_ASSERT(cubemapAtmosphere.GetViewTypes() & TextureDesc::ViewType::ShaderResource, "Source texture must have the ShaderResource flag set: %s", cubemapAtmosphere.GetDebugName().c_str());
		BF_CORE_ASSERT(prefilter.GetViewTypes() & TextureDesc::ViewType::UnorderedAccess, "Destination texture must have the UnorderedAccess flag set: %s", prefilter.GetDebugName().c_str());

		const uint32_t baseSize   = prefilter.GetWidth();
		const uint32_t mipCount   = prefilter.GetNumMips();
		const float sourceSize = static_cast<float>(cubemapAtmosphere.GetWidth());

		list.StartComputePass("GeneratePrefilter: " + cubemapAtmosphere.GetDebugName() + " -> " + prefilter.GetDebugName());

		ComputePSOInfo psoInfo;
		psoInfo.ComputeShader = D3D12Device::GetOrCreateShader("Prefilter_cs.hlsl");
		list.SetComputePSO(psoInfo);

		for (uint32_t mip = 0; mip < mipCount; ++mip)
		{
			const uint32_t size = std::max(1u, baseSize >> mip);
			const float roughness = mipCount > 1 ? static_cast<float>(mip) / static_cast<float>(mipCount - 1) : 0.0f;

			ShaderVariableBuilder(list)
				.Add(cubemapAtmosphere.GetSRV(SRVTextureViewInfo::Cubemap()))
				.Add(prefilter.GetUAV(UAVTextureViewInfo::Texture2DArray().Mip(mip)))
				.Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearClamp()))
				.Add(std::bit_cast<uint32_t>(roughness))
				.Add(std::bit_cast<uint32_t>(sourceSize))
				.Submit();

			list.Dispatch((size + 7) / 8, (size + 7) / 8, 6);
		}

		prefilter.GetResource().TransitionAll(list, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

		list.EndComputePass();
	}

	void GraphicsHelpers::SetFullscreenViewportAndRect(D3D12CommandList& list, uint32_t width, uint32_t height)
	{
		BF_PROFILE_EVENT();

		D3D12_VIEWPORT vp;
		vp.TopLeftX = 0.0f;
		vp.TopLeftY = 0.0f;
		vp.Width = static_cast<FLOAT>(width);
		vp.Height = static_cast<FLOAT>(height);
		vp.MinDepth = 0.0f;
		vp.MaxDepth = 1.0f;

		D3D12_RECT scissorRect = { 0u, 0u, static_cast<LONG>(width), static_cast<LONG>(height) };
		list.GetList()->RSSetScissorRects(1, &scissorRect);
		list.GetList()->RSSetViewports(1, &vp);
	}

	void GraphicsHelpers::SetBindlessDescriptorHeapsAndRootSignature(D3D12CommandList &list)
	{
		BF_PROFILE_EVENT();

		list.BeginGPUMarker("Set Bindless Descriptor Heaps and Root Signature");

		ID3D12DescriptorHeap *heaps[] = {D3D12Device::Get().GetDescriptorAllocatorSrvCbvUav().GetHeap().Get(), D3D12Device::Get().GetDescriptorAllocatorSampler().GetHeap().Get()};
		list.GetList()->SetDescriptorHeaps(_countof(heaps), heaps);

		list.GetList()->SetGraphicsRootSignature(D3D12Device::Get().GetBindlessRootSignature());
		list.GetList()->SetComputeRootSignature(D3D12Device::Get().GetBindlessRootSignature());

		list.EndGPUMarker();
	}
};
