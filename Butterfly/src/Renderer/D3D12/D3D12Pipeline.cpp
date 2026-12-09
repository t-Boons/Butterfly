#include "Renderer/D3D12/D3D12Pipeline.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"

namespace Butterfly
{
	uint64_t D3D12Pipeline::CalculateHash(const GraphicsPipelineDesc& desc)
	{
		const GraphicsPSOInfo& state = desc.State;
		uint64_t hash = HASH("GraphicsPSO");
		Utils::SumHash(hash, state.VertexShader ? state.VertexShader->GetHash() : 0);
		Utils::SumHash(hash, state.PixelShader ? state.PixelShader->GetHash() : 0);
		Utils::SumHash(hash, state.PrimitiveTopologyType);
		Utils::SumHash(hash, desc.DepthStencilFormat);
		Utils::SumHash(hash, desc.RenderTargets.NumRenderTargets);
		for (uint32_t i = 0; i < desc.RenderTargets.NumRenderTargets; ++i)
		{
			Utils::SumHash(hash, desc.RenderTargets.RTFormats[i]);
		}
		Utils::SumHash(hash, state.Rasterizer.CullMode);
		Utils::SumHash(hash, state.DepthStencil.EnableDepth && desc.DepthStencilFormat != DXGI_FORMAT_UNKNOWN);
		Utils::SumHash(hash, state.DepthStencil.DepthFunc);
		Utils::SumHash(hash, state.DepthStencil.WriteMask);
		for (const BlendState& blend : state.DepthStencil.BlendStates)
		{
			Utils::SumHash(hash, blend.EnableBlending);
			Utils::SumHash(hash, blend.SrcBlend);
			Utils::SumHash(hash, blend.DestBlend);
			Utils::SumHash(hash, blend.BlendOp);
			Utils::SumHash(hash, blend.SrcBlendAlpha);
			Utils::SumHash(hash, blend.DestBlendAlpha);
			Utils::SumHash(hash, blend.BlendOpAlpha);
			Utils::SumHash(hash, blend.RenderTargetWriteMask);
		}
		return hash;
	}

	uint64_t D3D12Pipeline::CalculateHash(const ComputePSOInfo& info)
	{
		uint64_t hash = HASH("ComputePSO");
		Utils::SumHash(hash, info.ComputeShader->GetHash());
		return hash;
	}

	D3D12Pipeline::D3D12Pipeline(const GraphicsPipelineDesc& desc)
		: m_hash(CalculateHash(desc))
	{
		BF_PROFILE_EVENT();

		const GraphicsPSOInfo& state = desc.State;
		PipelineStateStream pss;
		pss.RootSignature = D3D12Device::Get().GetBindlessRootSignature();
		pss.RTVFormats = desc.RenderTargets;
		pss.DSVFormat = desc.DepthStencilFormat;
		pss.PrimitiveTopologyType = state.PrimitiveTopologyType;

		if (state.VertexShader)
		{
			const auto blob = state.VertexShader->GetBlob();
			pss.VS = {blob->GetBufferPointer(), blob->GetBufferSize()};
		}
		if (state.PixelShader)
		{
			const auto blob = state.PixelShader->GetBlob();
			pss.PS = {blob->GetBufferPointer(), blob->GetBufferSize()};
		}

		CD3DX12_RASTERIZER_DESC rasterizer(pss.RasterizerState);
		rasterizer.CullMode = state.Rasterizer.CullMode;
		pss.RasterizerState = rasterizer;

		CD3DX12_DEPTH_STENCIL_DESC depthStencil(pss.DepthStencilState);
		depthStencil.DepthEnable = state.DepthStencil.EnableDepth && desc.DepthStencilFormat != DXGI_FORMAT_UNKNOWN;
		depthStencil.DepthFunc = state.DepthStencil.DepthFunc;
		depthStencil.DepthWriteMask = state.DepthStencil.WriteMask;
		pss.DepthStencilState = depthStencil;

		CD3DX12_BLEND_DESC blend(pss.BlendDesc);
		for (uint32_t i = 0; i < std::size(blend.RenderTarget); ++i)
		{
			const BlendState& source = state.DepthStencil.BlendStates[i];
			auto& target = blend.RenderTarget[i];
			target.BlendEnable = source.EnableBlending;
			target.SrcBlend = source.SrcBlend;
			target.DestBlend = source.DestBlend;
			target.BlendOp = source.BlendOp;
			target.SrcBlendAlpha = source.SrcBlendAlpha;
			target.DestBlendAlpha = source.DestBlendAlpha;
			target.BlendOpAlpha = source.BlendOpAlpha;
			target.RenderTargetWriteMask = source.RenderTargetWriteMask;
		}
		pss.BlendDesc = blend;

		D3D12_PIPELINE_STATE_STREAM_DESC pipelineStateStreamDesc = {sizeof(pss), &pss};
		ThrowIfFailed(D3D12Device::Get().GetDevice().CreatePipelineState(&pipelineStateStreamDesc, IID_PPV_ARGS(&m_pso)));
		m_pso->SetName(L"Graphics PSO");
	}

	D3D12Pipeline::D3D12Pipeline(const ComputePSOInfo& info)
		: m_hash(CalculateHash(info))
	{
		BF_PROFILE_EVENT();

		ComputePipelineStateStream pss;
		pss.RootSignature = D3D12Device::Get().GetBindlessRootSignature();
		const auto blob = info.ComputeShader->GetBlob();
		pss.CS = {blob->GetBufferPointer(), blob->GetBufferSize()};

		D3D12_PIPELINE_STATE_STREAM_DESC pipelineStateStreamDesc = {sizeof(pss), &pss};
		ThrowIfFailed(D3D12Device::Get().GetDevice().CreatePipelineState(&pipelineStateStreamDesc, IID_PPV_ARGS(&m_pso)));
		m_pso->SetName(L"Compute PSO");
	}

	D3D12Pipeline::~D3D12Pipeline()
	{
		COM_FREE(m_pso);
	}


	const D3D12Pipeline& PipelineCache::GetOrCreatePipeline(const GraphicsPipelineDesc& desc)
	{
		BF_PROFILE_EVENT();

		auto pso = s_pipelines.find(D3D12Pipeline::CalculateHash(desc));
		if (pso == s_pipelines.end())
		{
			auto pipeline = MakeScope<D3D12Pipeline>(desc);
			BF_CORE_LOG_TRACE("Created New Graphics PSO with hash: %llu", pipeline->GetHash());
			pso = s_pipelines.emplace(pipeline->GetHash(), std::move(pipeline)).first;
		}
		return *pso->second;
	}

	PipelineCache::~PipelineCache()
	{
		s_pipelines.clear();
	}
	
	const D3D12Pipeline& PipelineCache::GetOrCreatePipeline(const ComputePSOInfo& info)
	{
		BF_PROFILE_EVENT();

		auto pso = s_pipelines.find(D3D12Pipeline::CalculateHash(info));
		if (pso == s_pipelines.end())
		{
			auto pipeline = MakeScope<D3D12Pipeline>(info);
			BF_CORE_LOG_TRACE("Created New Compute PSO with hash: %llu", pipeline->GetHash());
			pso = s_pipelines.emplace(pipeline->GetHash(), std::move(pipeline)).first;
		}
		return *pso->second;
	}
}
