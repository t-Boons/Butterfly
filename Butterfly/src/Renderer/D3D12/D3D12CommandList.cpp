#include "Renderer/D3D12/D3D12CommandList.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"


namespace Butterfly
{
	namespace Utils
	{
		inline D3D_PRIMITIVE_TOPOLOGY GetPrimitiveTopologyFromType(D3D12_PRIMITIVE_TOPOLOGY_TYPE type)
		{
			switch (type)
			{
			case D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT:
				return D3D_PRIMITIVE_TOPOLOGY_POINTLIST;
			case D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE:
				return D3D_PRIMITIVE_TOPOLOGY_LINELIST;
			case D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE:
				return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
			case D3D12_PRIMITIVE_TOPOLOGY_TYPE_PATCH:
				return D3D_PRIMITIVE_TOPOLOGY_1_CONTROL_POINT_PATCHLIST;
			default:
				BF_CORE_LOG_CRITICAL("Unknown primitive topology type: %d", static_cast<int>(type));
				return D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
			}
		}
	}

	RenderViewport RenderViewport::FromTexture(const Texture& texture)
	{
		RenderViewport viewport;
		viewport.Width = texture.GetWidth();
		viewport.Height = texture.GetHeight();
		return viewport;
	}

	D3D12CommandList::D3D12CommandList(D3D12Device& device, D3D12_COMMAND_LIST_TYPE type)
		: m_device(device), m_hasExecuted(false), m_cmdListClosed(false)
	{
		BF_PROFILE_EVENT();

		ThrowIfFailed(m_device.GetDevice().CreateCommandAllocator(type, IID_PPV_ARGS(&m_allocator)));
		ThrowIfFailed(m_device.GetDevice().CreateCommandList(0, type, m_allocator, nullptr, IID_PPV_ARGS(&m_cmdList)));
	}

	D3D12CommandList::~D3D12CommandList()
	{
		BF_PROFILE_EVENT();

		COM_FREE(m_cmdList);
		COM_FREE(m_allocator);
	}

	void D3D12CommandList::Reset()
	{
		BF_PROFILE_EVENT();

		if (!m_cmdListClosed)
		{
			m_cmdList->Close();
		}

		m_hasExecuted = false;
		m_allocator->Reset();
		m_cmdList->Reset(m_allocator, nullptr);

		m_cmdListClosed = false;
		m_bindlessBound = false;

		ResetRenderState();
	}

	void D3D12CommandList::Close()
	{
		BF_PROFILE_EVENT();

		if (!m_cmdListClosed)
		{
			m_cmdList->Close();
			m_cmdListClosed = true;
		}
	}

	void D3D12CommandList::BeginGPUMarker(const std::string& str)
	{
		m_cmdList->BeginEvent(1u, str.c_str(), static_cast<uint32_t>(str.size() + 1));
	}

	void D3D12CommandList::SetRenderTargets(const RenderTargetSetInfo& info)
	{
		BF_PROFILE_EVENT();
		BF_CORE_ASSERT(m_currentActivePassType == PassType::Raster, "SetRenderTargets can only be called during a raster pass.");

		D3D12_RT_FORMAT_ARRAY colorFormats{};
		std::array<D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT> colorViews{};
		for (Texture* colorTarget : info.ColorTargets)
		{
			if (colorTarget)
			{
				auto view = colorTarget->GetArraySize() > 1 ? RTVTextureViewInfo::Texture2DArray() : RTVTextureViewInfo::Texture2D();
				const RenderTargetView& rtv = colorTarget->GetRTV(view.Mip(info.ColorMip).Slices(info.ColorSlice, 1));
				PrepareForUse(rtv);

				const uint32_t index = colorFormats.NumRenderTargets++;
				colorFormats.RTFormats[index] = colorTarget->GetFormat();
				colorViews[index] = rtv.GetHandle();
			}
		}

		DXGI_FORMAT depthFormat = DXGI_FORMAT_UNKNOWN;
		D3D12_CPU_DESCRIPTOR_HANDLE depthView{};
		if (Texture* depthTarget = info.DepthStencilTarget)
		{
			auto view = depthTarget->GetArraySize() > 1 ? DSVTextureViewInfo::Texture2DArray() : DSVTextureViewInfo::Texture2D();
			const DepthStencilView& dsv = depthTarget->GetDSV(view.Mip(0).Slices(info.DepthStencilSlice, 1));
			depthTarget->GetResource().TransitionAll(*this, D3D12_RESOURCE_STATE_DEPTH_WRITE);
			depthFormat = depthTarget->GetFormat();
			depthView = dsv.GetHandle();
		}

		if (m_graphicsPSOBound == PSOBindState::Bound &&
			(depthFormat != m_depthStencilFormat || colorFormats.NumRenderTargets != m_colorTargetFormats.NumRenderTargets ||
			 !std::equal(std::begin(colorFormats.RTFormats), std::end(colorFormats.RTFormats), std::begin(m_colorTargetFormats.RTFormats))))
		{
			m_graphicsPSOBound = PSOBindState::Set;
		}

		m_colorTargetFormats = colorFormats;
		m_depthStencilFormat = depthFormat;
		m_cmdList->OMSetRenderTargets(colorFormats.NumRenderTargets, colorFormats.NumRenderTargets ? colorViews.data() : nullptr,
			false, info.DepthStencilTarget ? &depthView : nullptr);
	}

	void D3D12CommandList::SetRootConstants(const void* data, uint32_t numDWords)
	{
		BF_PROFILE_EVENT();
		BF_CORE_ASSERT(m_currentActivePassType == PassType::Raster || m_currentActivePassType == PassType::Compute, "SetRootConstants can only be called during a raster or compute pass.");

		BF_CORE_ASSERT(data != nullptr, "D3D12CommandList::SetRootConstants called with null data.");
		BF_CORE_ASSERT(numDWords > 0, "D3D12CommandList::SetRootConstants called with numDWords <= 0.");

		if(m_currentActivePassType == PassType::Raster)
			m_cmdList->SetGraphicsRoot32BitConstants(0, numDWords, data, 0);
		else if(m_currentActivePassType == PassType::Compute)
			m_cmdList->SetComputeRoot32BitConstants(0, numDWords, data, 0);
	}

	void D3D12CommandList::PrepareForUse(const D3D12View& view)
	{
		BF_PROFILE_EVENT();

		view.GetResource().TransitionRange(*this, view.GetRequiredState(), view.GetSubresourceRange());
	}

	void D3D12CommandList::ClearRenderTargets(const RenderTargetClearInfo& info)
	{
		BF_PROFILE_EVENT();
		BF_CORE_ASSERT(m_currentActivePassType == PassType::Raster, "ClearRenderTargets can only be called during a raster pass.");

		if (Texture* colorTarget = info.ColorTarget)
		{
			auto view = colorTarget->GetArraySize() > 1 ? RTVTextureViewInfo::Texture2DArray() : RTVTextureViewInfo::Texture2D();
			colorTarget->GetResource().TransitionAll(*this, D3D12_RESOURCE_STATE_RENDER_TARGET);
			const RenderTargetView& rtv = colorTarget->GetRTV(view.Mip(0).Slices(info.Slice, info.SliceCount));
			m_cmdList->ClearRenderTargetView(rtv.GetHandle(), &info.ClearColor[0], 0, nullptr);
		}

		if (Texture* depthTarget = info.DepthStencilTarget)
		{
			auto view = depthTarget->GetArraySize() > 1 ? DSVTextureViewInfo::Texture2DArray() : DSVTextureViewInfo::Texture2D();
			const DepthStencilView& dsv = depthTarget->GetDSV(view.Mip(0).Slices(info.Slice, info.SliceCount));
			const DXGI_FORMAT format = depthTarget->GetFormat();
			D3D12_CLEAR_FLAGS flags = D3D12_CLEAR_FLAG_DEPTH;
			if (format == DXGI_FORMAT_D24_UNORM_S8_UINT || format == DXGI_FORMAT_D32_FLOAT_S8X24_UINT)
			{
				flags |= D3D12_CLEAR_FLAG_STENCIL;
			}
			depthTarget->GetResource().TransitionAll(*this, D3D12_RESOURCE_STATE_DEPTH_WRITE);
			m_cmdList->ClearDepthStencilView(dsv.GetHandle(), flags, info.DepthValue, info.StencilValue, 0, nullptr);
		}
	}

	void D3D12CommandList::StartComputePass(const std::string& name)
	{
		BF_PROFILE_EVENT();
		
		BF_CORE_ASSERT(m_currentActivePassType == PassType::None, "D3D12CommandList::StartComputePass called while a pass is already recording. Call EndCompute pass on: %s", m_passName.c_str());
		
		ResetRenderState();
		m_currentActivePassType = PassType::Compute;
		
		BeginGPUMarker(name);
		m_passName = name;

		BindBindless();
	}

	void D3D12CommandList::EndComputePass()
	{
		BF_PROFILE_EVENT();
		BF_CORE_ASSERT(m_currentActivePassType != PassType::None, "D3D12CommandList::EndComputePass called without a matching StartComputePass.");
		BF_CORE_ASSERT(m_currentActivePassType == PassType::Compute, "D3D12CommandList::EndComputePass called outside of a compute pass.");

		EndGPUMarker();
		ResetRenderState();
	}

	void D3D12CommandList::StartRasterPass(const std::string& name)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(m_currentActivePassType == PassType::None, "D3D12CommandList::StartRasterPass called while a pass is already recording. Call EndRasterPass on: %s", m_passName.c_str());

		ResetRenderState();
		m_currentActivePassType = PassType::Raster;

		
		BeginGPUMarker(name);
		m_passName = name;

		BindBindless();
	}

	void D3D12CommandList::EndRasterPass()
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(m_currentActivePassType != PassType::None, "D3D12CommandList::EndRasterPass called without a matching StartRasterPass.");
		BF_CORE_ASSERT(m_currentActivePassType == PassType::Raster, "D3D12CommandList::EndRasterPass called outside of a raster pass.");
		
		EndGPUMarker();
		ResetRenderState();
	}

	void D3D12CommandList::StartCopyPass(const std::string& name)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(m_currentActivePassType == PassType::None, "D3D12CommandList::StartCopyPass called while a pass is already recording. Call EndCopyPass on: %s", m_passName.c_str());

		ResetRenderState();
		m_currentActivePassType = PassType::Copy;

		BeginGPUMarker(name);
		m_passName = name;

		BindBindless();
	}

	void D3D12CommandList::EndCopyPass()
	{
		BF_PROFILE_EVENT();
		BF_CORE_ASSERT(m_currentActivePassType != PassType::None, "D3D12CommandList::EndCopyPass called without a matching StartCopyPass.");
		BF_CORE_ASSERT(m_currentActivePassType == PassType::Copy, "D3D12CommandList::EndCopyPass called outside of a copy pass.");

		EndGPUMarker();
		ResetRenderState();
	}

	void D3D12CommandList::ResetRenderState()
	{
		m_currentActivePassType = PassType::None;
		m_colorTargetFormats = {};
		m_depthStencilFormat = DXGI_FORMAT_UNKNOWN;
		m_graphicsPSOBound = PSOBindState::Unset;
		m_computePSOBound = PSOBindState::Unset;
	}

	void D3D12CommandList::SetGraphicsPSO(const GraphicsPSOInfo& pso)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(m_currentActivePassType == PassType::Raster, "D3D12CommandList::SetGraphicsPSO needs to be a raster pass.");
		BF_CORE_ASSERT(!pso.PixelShader || pso.PixelShader->GetType() == ShaderType::Pixel, "D3D12CommandList::SetGraphicsPSO Shader is not a Pixel shader.");
		BF_CORE_ASSERT(!pso.VertexShader || pso.VertexShader->GetType() == ShaderType::Vertex, "D3D12CommandList::SetGraphicsPSO Shader is not a Vertex shader.");

		m_currentPSO = pso;
		m_graphicsPSOBound = PSOBindState::Set;
	}

	void D3D12CommandList::SetComputePSO(const ComputePSOInfo& pso)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(m_currentActivePassType == PassType::Compute, "D3D12CommandList::SetComputePSO can only be called during a compute pass.");
		BF_CORE_ASSERT(pso.ComputeShader, "D3D12CommandList::SetComputePSO needs to have a ComputeShader.");
		BF_CORE_ASSERT(pso.ComputeShader->GetType() == ShaderType::Compute, "D3D12CommandList::SetComputePSO Shader is not a Compute shader.");

		m_currentComputePSO = pso;
		m_computePSOBound = PSOBindState::Set;
	}

	void D3D12CommandList::BindGraphicsPSO()
	{
		BF_PROFILE_EVENT();

		if (m_graphicsPSOBound == PSOBindState::Bound)
			return;
		BF_CORE_ASSERT(m_graphicsPSOBound == PSOBindState::Set, "D3D12CommandList::BindGraphicsPSO called without a set graphics PSO.");
		BF_CORE_ASSERT(m_colorTargetFormats.NumRenderTargets == 0 || m_currentPSO.PixelShader, "D3D12CommandList::BindGraphicsPSO needs a pixel shader when color targets are bound.");

		GraphicsPipelineDesc desc{m_currentPSO, m_colorTargetFormats, m_depthStencilFormat};
		if (m_depthStencilFormat == DXGI_FORMAT_UNKNOWN && m_currentPSO.DepthStencil.EnableDepth)
		{
			BF_CORE_LOG_WARN("D3D12CommandList::SetGraphicsPSO DepthStencil.EnableDepth is true but no DSV is bound.");
		}

		m_cmdList->IASetPrimitiveTopology(Utils::GetPrimitiveTopologyFromType(m_currentPSO.PrimitiveTopologyType));
		const D3D12Pipeline& pipeline = D3D12Device::GetOrCreatePipeline(desc);

		{
			BF_PROFILE_EVENT("SetGraphicsPSO::SetPipelineState");
			m_cmdList->SetPipelineState(pipeline.GetHW());
		}

		m_graphicsPSOBound = PSOBindState::Bound;
	}

	void D3D12CommandList::BindComputePSO()
	{
		if (m_computePSOBound == PSOBindState::Bound)
			return;

		BF_CORE_ASSERT(m_computePSOBound == PSOBindState::Set, "D3D12CommandList::BindComputePSO called without a set compute PSO.");

		const D3D12Pipeline& pipeline = D3D12Device::GetOrCreatePipeline(m_currentComputePSO);
		m_cmdList->SetPipelineState(pipeline.GetHW());

		m_computePSOBound = PSOBindState::Bound;
	}

	void D3D12CommandList::SetIndexBuffer(const IndexBuffer& buffer)
	{
		BF_PROFILE_EVENT();
		BF_CORE_ASSERT(m_currentActivePassType == PassType::Raster, "D3D12CommandList::SetIndexBuffer can only be called during a graphics pass.");

		m_cmdList->IASetIndexBuffer(&buffer.GetIBV());
	}
	
	void D3D12CommandList::SetViewport(const RenderViewport& viewport)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(viewport.Width > 0 && viewport.Height > 0, "Viewport dimensions must be greater than zero.");
		BF_CORE_ASSERT(m_currentActivePassType == PassType::Raster, "D3D12CommandList::SetViewport can only be called during a graphics pass.");

		D3D12_VIEWPORT vp;
		vp.TopLeftX = 0.0f;
		vp.TopLeftY = 0.0f;
		vp.Width = static_cast<FLOAT>(viewport.Width);
		vp.Height = static_cast<FLOAT>(viewport.Height);
		vp.MinDepth = 0.0f;
		vp.MaxDepth = 1.0f;

		D3D12_RECT scissorRect = { 0u, 0u, static_cast<LONG>(viewport.Width), static_cast<LONG>(viewport.Height) };
		m_cmdList->RSSetScissorRects(1, &scissorRect);
		m_cmdList->RSSetViewports(1, &vp);
	}

	void D3D12CommandList::DrawIndexedInstanced(uint32_t indexCount, uint32_t instanceCount, uint32_t startIndexLocation, int32_t baseVertexLocation, uint32_t startInstanceLocation)
	{
		BF_CORE_ASSERT(m_bindlessBound, "D3D12CommandList::DrawIndexedInstanced Bindless descriptor heaps and root signature must be set before drawing. Call StartRasterPass before drawing.");
		BF_CORE_ASSERT(m_currentActivePassType == PassType::Raster, "D3D12CommandList::DrawIndexedInstanced can only be called during a graphics pass.");

		BindGraphicsPSO();

		m_cmdList->DrawIndexedInstanced(indexCount, instanceCount, startIndexLocation, baseVertexLocation, startInstanceLocation);
	}

	void D3D12CommandList::DrawInstanced(uint32_t vertexCount, uint32_t instanceCount, uint32_t startVertexLocation, uint32_t startInstanceLocation)
	{
		BF_CORE_ASSERT(m_bindlessBound, "D3D12CommandList::DrawInstanced Bindless descriptor heaps and root signature must be set before drawing. Call StartRasterPass before drawing.");
		BF_CORE_ASSERT(m_currentActivePassType == PassType::Raster, "D3D12CommandList::DrawInstanced can only be called during a graphics pass.");

		BindGraphicsPSO();

		m_cmdList->DrawInstanced(vertexCount, instanceCount, startVertexLocation, startInstanceLocation);
	}

	void D3D12CommandList::Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ)
	{
		BF_CORE_ASSERT(m_bindlessBound, "D3D12CommandList::Dispatch Bindless descriptor heaps and root signature must be set before dispatching. Call StartComputePass before dispatching.");
		BF_CORE_ASSERT(m_currentActivePassType == PassType::Compute, "D3D12CommandList::Dispatch can only be called during a compute pass.");

		BindComputePSO();

		m_cmdList->Dispatch(threadGroupCountX, threadGroupCountY, threadGroupCountZ);
	}

	void D3D12CommandList::BindBindless()
	{
		if (!m_bindlessBound)
		{
			GraphicsHelpers::SetBindlessDescriptorHeapsAndRootSignature(*this);
			m_bindlessBound = true;
		}
	}

	void D3D12CommandList::EndGPUMarker()
	{
		m_cmdList->EndEvent();
	}
}
