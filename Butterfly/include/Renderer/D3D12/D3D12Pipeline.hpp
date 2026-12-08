#pragma once
#include "D3D12Common.hpp"

#include "Renderer/D3D12/D3D12Shader.hpp"

namespace Butterfly
{
	struct GraphicsPipelineDesc;
	struct ComputePSOInfo;
	class D3D12Pipeline : private NonCopyable
	{
	public:
		explicit D3D12Pipeline(const GraphicsPipelineDesc& desc);
		explicit D3D12Pipeline(const ComputePSOInfo& info);
		~D3D12Pipeline();

		ID3D12PipelineState* GetHW() const { return m_pso; }
		uint64_t GetHash() const { return m_hash; }

	private:
		friend class PipelineCache;
		static uint64_t CalculateHash(const GraphicsPipelineDesc& desc);
		static uint64_t CalculateHash(const ComputePSOInfo& info);

		const uint64_t m_hash;
		ID3D12PipelineState* m_pso = nullptr;
	};

	class PipelineCache
	{
	public:
		const D3D12Pipeline& GetOrCreatePipeline(const GraphicsPipelineDesc& desc);
		const D3D12Pipeline& GetOrCreatePipeline(const ComputePSOInfo& info);

		~PipelineCache();
	private:
		std::unordered_map<uint64_t, ScopePtr<D3D12Pipeline>> s_pipelines;
	};


	struct BlendState
	{
		bool EnableBlending = false;
		D3D12_BLEND SrcBlend = D3D12_BLEND_SRC_ALPHA;
		D3D12_BLEND DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
		D3D12_BLEND_OP BlendOp = D3D12_BLEND_OP_ADD;

		D3D12_BLEND SrcBlendAlpha = D3D12_BLEND_SRC_ALPHA;
		D3D12_BLEND DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
		D3D12_BLEND_OP BlendOpAlpha = D3D12_BLEND_OP_ADD;

		D3D12_COLOR_WRITE_ENABLE RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
	};

	struct DepthStencilState
	{
		BlendState BlendStates[8];
		D3D12_COMPARISON_FUNC DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
		D3D12_DEPTH_WRITE_MASK WriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
		bool EnableDepth = true;
	};

	struct RasterizerState
	{
		D3D12_CULL_MODE CullMode = D3D12_CULL_MODE_BACK;
	};

	struct GraphicsPSOInfo
	{
		D3D12_PRIMITIVE_TOPOLOGY_TYPE PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
		Shader* VertexShader = nullptr;
		Shader* PixelShader = nullptr;
		RasterizerState Rasterizer;
		DepthStencilState DepthStencil;	
	};

	struct GraphicsPipelineDesc
	{
		GraphicsPSOInfo State;
		D3D12_RT_FORMAT_ARRAY RenderTargets{};
		DXGI_FORMAT DepthStencilFormat = DXGI_FORMAT_UNKNOWN;
	};

	struct ComputePSOInfo
	{
		Shader* ComputeShader;
	};
}
