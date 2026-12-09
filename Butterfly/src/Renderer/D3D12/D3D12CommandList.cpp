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
		m_currentPassType = PassType::None;
		m_passRecording = false;
		m_passName = "";
	}

	void D3D12CommandList::Close()
	{
		BF_PROFILE_EVENT();

		if (!m_cmdListClosed)
		{
			m_cmdList->Close();
			m_cmdListClosed = true;
			return;
		}
	}

	void D3D12CommandList::BeginGPUMarker(const std::string& str)
	{
		m_cmdList->BeginEvent(1u, str.c_str(), static_cast<uint32_t>(str.size() + 1));
	}

	void D3D12CommandList::StartRenderPass(const RasterPassStartInfo& info, const std::string& name)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(!m_passRecording, "D3D12CommandList::StartRenderPass called while a pass is already recording. Call EndRenderPass on: %s", m_passName.c_str());
		m_passRecording = true;
		m_psoBound = false;
		m_currentPassType = PassType::Raster;

		if (!m_bindlessBound)
		{
			GraphicsCommands::SetBindlessDescriptorHeapsAndRootSignature(*this);
			m_bindlessBound = true;
		}

		BeginGPUMarker(name);
		m_passName = name;

		if (info.RenderTarget)
		{
			SetColorTarget(*info.RenderTarget);

			if (info.RenderTargetLoadOp == LoadOP::Clear)
			{
				m_cmdList->ClearRenderTargetView(info.RenderTarget->GetRTV(RTVTextureViewInfo::Texture2D()).GetHandle(), &info.ClearColor[0], 0, nullptr);
			}
		}

		if (info.DepthStencil)
		{
			SetDepthStencilTarget(*info.DepthStencil);

			if (info.DepthStencilLoadOp == LoadOP::Clear)
			{
				m_cmdList->ClearDepthStencilView(info.DepthStencil->GetDSV(DSVTextureViewInfo::Texture2D()).GetHandle(), D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, info.DepthValue, 0, 0, nullptr);
			}
		}
	}

	void D3D12CommandList::SetColorTarget(Texture& color, uint32_t slice, uint32_t mip)
	{
		m_colorTexture.clear();
		m_colorTextureView.clear();
		m_colorTexture.push_back(&color);
		auto view = color.GetArraySize() > 1 ? RTVTextureViewInfo::Texture2DArray() : RTVTextureViewInfo::Texture2D();
		m_colorTextureView.push_back(color.GetRTV(view.Mip(mip).Slices(slice, 1)).GetHandle());
		color.GetResource().TransitionAll(*this, D3D12_RESOURCE_STATE_RENDER_TARGET);

		D3D12_CPU_DESCRIPTOR_HANDLE* dsvHandle = m_depthStencilTexture ? &m_depthStencilView : nullptr;
		m_cmdList->OMSetRenderTargets(static_cast<uint32_t>(m_colorTextureView.size()), m_colorTextureView.data(), false, dsvHandle);
	}

	void D3D12CommandList::SetDepthStencilTarget(Texture& depthStencil, uint32_t slice)
	{
		BF_PROFILE_EVENT();

		m_depthStencilTexture = &depthStencil;

		m_depthStencilView = depthStencil.GetDSV(DSVTextureViewInfo::Texture2DArray().Mip(0).Slices(slice, 1)).GetHandle();
		depthStencil.GetResource().TransitionAll(*this, D3D12_RESOURCE_STATE_DEPTH_WRITE);
		D3D12_CPU_DESCRIPTOR_HANDLE* dsvHandle = m_depthStencilTexture ? &m_depthStencilView : nullptr;
		m_cmdList->OMSetRenderTargets(static_cast<uint32_t>(m_colorTextureView.size()), m_colorTextureView.data(), false, dsvHandle);
	}

	void D3D12CommandList::SetRootConstants(const void* data, uint32_t numDWords)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(data != nullptr, "D3D12CommandList::SetRootConstants called with null data.");
		BF_CORE_ASSERT(numDWords > 0, "D3D12CommandList::SetRootConstants called with numDWords <= 0.");

		if(m_currentPassType == PassType::Raster)
			m_cmdList->SetGraphicsRoot32BitConstants(0, numDWords, data, 0);
		else if(m_currentPassType == PassType::Compute)
			m_cmdList->SetComputeRoot32BitConstants(0, numDWords, data, 0);
	}

	void D3D12CommandList::PrepareForUse(const D3D12View& view)
	{
		BF_PROFILE_EVENT();

		view.GetResource().TransitionRange(*this, view.GetRequiredState(), view.GetSubresourceRange());
	}

	void D3D12CommandList::ClearColorTarget(Texture& color, const glm::vec4& clearColor, uint32_t slice, uint32_t sliceCount)
	{
		BF_PROFILE_EVENT();

		color.GetResource().TransitionAll(*this, D3D12_RESOURCE_STATE_RENDER_TARGET);
		m_cmdList->ClearRenderTargetView(color.GetRTV(RTVTextureViewInfo::Texture2D().Slices(slice, sliceCount)).GetHandle(), &clearColor[0], 0, nullptr);
	}

	void D3D12CommandList::ClearDepthStencilTarget(Texture& depthStencil, float depthValue, uint8_t stencilValue, uint32_t slice, uint32_t sliceCount)
	{
		BF_PROFILE_EVENT();

		if(depthStencil.GetFormat() == DXGI_FORMAT_D32_FLOAT)
		{
			m_cmdList->ClearDepthStencilView(depthStencil.GetDSV(DSVTextureViewInfo::Texture2DArray().Slices(slice, sliceCount)).GetHandle(), D3D12_CLEAR_FLAG_DEPTH, depthValue, stencilValue, 0, nullptr);
		}
		else
		{
			m_cmdList->ClearDepthStencilView(depthStencil.GetDSV(DSVTextureViewInfo::Texture2DArray().Slices(slice, sliceCount)).GetHandle(), D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, depthValue, stencilValue, 0, nullptr);
		}
	}

	void D3D12CommandList::StartComputePass(const std::string& name)
	{
		BF_PROFILE_EVENT();
		
		BF_CORE_ASSERT(!m_passRecording, "D3D12CommandList::StartComputePass called while a pass is already recording. Call EndCompute pass on: %s", m_passName.c_str());
		m_passRecording = true;
		m_psoBound = false;
		m_currentPassType = PassType::Compute;
		
		BeginGPUMarker(name);
		m_passName = name;

		if (!m_bindlessBound)
		{
			GraphicsCommands::SetBindlessDescriptorHeapsAndRootSignature(*this);
			m_bindlessBound = true;
		}
	}

	void D3D12CommandList::EndComputePass()
	{
		BF_PROFILE_EVENT();
		BF_CORE_ASSERT(m_passRecording, "D3D12CommandList::EndComputePass called without a matching StartComputePass.");
		BF_CORE_ASSERT(m_currentPassType == PassType::Compute, "D3D12CommandList::EndComputePass called without a matching StartComputePass.");
		m_passRecording = false;
		m_psoBound = false;
		
		m_currentPassType = PassType::None;
		EndGPUMarker();
	}

	void D3D12CommandList::EndRenderPass()
	{
		BF_PROFILE_EVENT();
		BF_CORE_ASSERT(m_passRecording, "D3D12CommandList::EndRenderPass called without a matching StartRenderPass.");
		BF_CORE_ASSERT(m_currentPassType == PassType::Raster, "D3D12CommandList::EndRenderPass called without a matching StartRenderPass.");

		m_passRecording = false;
		m_psoBound = false;
		
		m_currentPassType = PassType::None;

		// Reset bound render targets and depth stencil to null to avoid accidental usage outside of a render pass.
		m_colorTexture.clear();
		m_colorTextureView.clear();
		m_depthStencilTexture = nullptr;
		m_depthStencilView = {};

		EndGPUMarker();
	}

	void D3D12CommandList::SetGraphicsPSO(const GraphicsPSOInfo& pso)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(m_colorTexture.empty() && !pso.PixelShader || !m_colorTexture.empty() && pso.PixelShader, "D3D12CommandList::SetGraphicsPSO needs to have a PixelShader.");
		BF_CORE_ASSERT(m_currentPassType == PassType::Raster, "D3D12CommandList::SetGraphicsPSO needs to be a raster pass.");
		BF_CORE_ASSERT(!pso.PixelShader || pso.PixelShader->GetType() == ShaderType::Pixel, "D3D12CommandList::SetGraphicsPSO Shader is not a Pixel shader.");
		BF_CORE_ASSERT(!pso.VertexShader || pso.VertexShader->GetType() == ShaderType::Vertex, "D3D12CommandList::SetGraphicsPSO Shader is not a Vertex shader.");

		GraphicsPipelineDesc desc{pso};
		
		desc.RenderTargets.NumRenderTargets = static_cast<uint32_t>(m_colorTexture.size());
		for (size_t i = 0; i < m_colorTexture.size(); ++i)
		{
			desc.RenderTargets.RTFormats[i] = m_colorTexture[i]->GetFormat();
		}
		if (m_depthStencilTexture)
		{
			desc.DepthStencilFormat = m_depthStencilTexture->GetFormat();
		}
		else if (pso.DepthStencil.EnableDepth)
		{
			BF_CORE_LOG_WARN("D3D12CommandList::SetGraphicsPSO DepthStencil.EnableDepth is true but no DSV is bound.");
		}

		m_cmdList->IASetPrimitiveTopology(Utils::GetPrimitiveTopologyFromType(pso.PrimitiveTopologyType));
		const D3D12Pipeline& pipeline = D3D12Device::GetOrCreatePipeline(desc);
		m_cmdList->SetPipelineState(pipeline.GetHW());

		m_psoBound = true;
	}

	void D3D12CommandList::SetComputePSO(const ComputePSOInfo& pso)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(m_currentPassType == PassType::Compute, "D3D12CommandList::SetComputePSO can only be called during a compute pass.");
		BF_CORE_ASSERT(pso.ComputeShader, "D3D12CommandList::SetComputePSO needs to have a ComputeShader.");
		BF_CORE_ASSERT(pso.ComputeShader->GetType() == ShaderType::Compute, "D3D12CommandList::SetComputePSO Shader is not a Compute shader.");

		const D3D12Pipeline& pipeline = D3D12Device::GetOrCreatePipeline(pso);
		m_cmdList->SetPipelineState(pipeline.GetHW());

		m_psoBound = true;
	}

	void D3D12CommandList::SetIndexBuffer(const IndexBuffer& buffer)
	{
		BF_PROFILE_EVENT();

		m_cmdList->IASetIndexBuffer(&buffer.GetIBV());
	}
	
	void D3D12CommandList::SetViewport(const RenderViewport& viewport)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(viewport.Width > 0 && viewport.Height > 0, "Viewport dimensions must be greater than zero.");
		BF_CORE_ASSERT(m_currentPassType == PassType::Raster, "D3D12CommandList::SetViewport can only be called during a graphics pass.");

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
		BF_CORE_ASSERT(m_bindlessBound, "D3D12CommandList::DrawIndexedInstanced Bindless descriptor heaps and root signature must be set before drawing. Call StartRenderPass before drawing.");
		BF_CORE_ASSERT(m_psoBound, "D3D12CommandList::DrawIndexedInstanced Graphics PSO must be set before drawing.");
		BF_CORE_ASSERT(m_currentPassType == PassType::Raster, "D3D12CommandList::DrawIndexedInstanced can only be called during a graphics pass.");
		BF_CORE_ASSERT(m_passRecording, "D3D12CommandList::DrawIndexedInstanced can only be called while a pass is being recorded.");

		m_cmdList->DrawIndexedInstanced(indexCount, instanceCount, startIndexLocation, baseVertexLocation, startInstanceLocation);
	}

	void D3D12CommandList::DrawInstanced(uint32_t vertexCount, uint32_t instanceCount, uint32_t startVertexLocation, uint32_t startInstanceLocation)
	{
		BF_CORE_ASSERT(m_bindlessBound, "D3D12CommandList::DrawInstanced Bindless descriptor heaps and root signature must be set before drawing. Call StartRenderPass before drawing.");
		BF_CORE_ASSERT(m_psoBound, "D3D12CommandList::DrawInstanced Graphics PSO must be set before drawing.");
		BF_CORE_ASSERT(m_currentPassType == PassType::Raster, "D3D12CommandList::DrawInstanced can only be called during a graphics pass.");
		BF_CORE_ASSERT(m_passRecording, "D3D12CommandList::DrawInstanced can only be called while a pass is being recorded.");

		m_cmdList->DrawInstanced(vertexCount, instanceCount, startVertexLocation, startInstanceLocation);
	}

	void D3D12CommandList::Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ)
	{
		BF_CORE_ASSERT(m_bindlessBound, "D3D12CommandList::Dispatch Bindless descriptor heaps and root signature must be set before dispatching. Call StartComputePass before dispatching.");
		BF_CORE_ASSERT(m_psoBound, "D3D12CommandList::Dispatch Compute PSO must be set before dispatching.");
		BF_CORE_ASSERT(m_currentPassType == PassType::Compute, "D3D12CommandList::Dispatch can only be called during a compute pass.");
		BF_CORE_ASSERT(m_passRecording, "D3D12CommandList::Dispatch can only be called while a pass is being recorded.");

		m_cmdList->Dispatch(threadGroupCountX, threadGroupCountY, threadGroupCountZ);
	}

	void D3D12CommandList::EndGPUMarker()
	{
		m_cmdList->EndEvent();
	}
}
