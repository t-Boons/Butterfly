#pragma once
#include "D3D12Common.hpp"

namespace Butterfly
{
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
		class Shader* VertexShader = nullptr;
		class Shader* PixelShader = nullptr;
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
		class Shader* ComputeShader;
	};
}