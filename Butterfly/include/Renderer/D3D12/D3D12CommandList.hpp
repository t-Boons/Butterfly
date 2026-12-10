#pragma once
#include "D3D12Common.hpp"
#include "Renderer/CommandList.hpp"
#include "Renderer/D3D12/D3D12PipelineInfo.hpp"

namespace Butterfly
{
	class Texture;
	struct GraphicsPSOInfo;
	struct ComputePSOInfo;
	class D3D12View;
	class IndexBuffer;
	class D3D12Device;
	class D3D12CommandList;

	struct RenderViewport
	{
		static RenderViewport FromTexture(const Texture& texture);

		uint32_t Width = 1;
		uint32_t Height = 1;
	};

	struct RenderTargetSetInfo
	{
		std::array<Texture*, D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT> ColorTargets{};
		Texture* DepthStencilTarget = nullptr;
		uint32_t ColorSlice = 0;
		uint32_t ColorMip = 0;
		uint32_t DepthStencilSlice = 0;
	};

	struct RenderTargetClearInfo
	{
		Texture* ColorTarget = nullptr;
		Texture* DepthStencilTarget = nullptr;
		glm::vec4 ClearColor{0.0f};
		float DepthValue = 1.0f;
		uint8_t StencilValue = 0u;
		uint32_t Slice = 0;
		uint32_t SliceCount = 1;
	};

	class D3D12CommandList : public CommandList
	{
	public:
		enum class PassType
		{
			None,
			Raster,
			Compute,
			Copy
		};

		~D3D12CommandList();
		
		virtual void Reset() override;
		virtual void Close() override;
		virtual void BeginGPUMarker(const std::string& str) override;
		virtual void EndGPUMarker() override;
		
		void StartRasterPass(const std::string& name);
		void StartComputePass(const std::string& name);
		void StartCopyPass(const std::string& name);
		void EndRasterPass();
		void EndComputePass();
		void EndCopyPass();
		
		void SetRenderTargets(const RenderTargetSetInfo& info);
		void ClearRenderTargets(const RenderTargetClearInfo& info);
		
		void SetGraphicsPSO(const GraphicsPSOInfo& pso);
		void SetComputePSO(const ComputePSOInfo& pso);
		
		void SetIndexBuffer(const IndexBuffer& buffer);
		
		void SetViewport(const RenderViewport& viewport);
		
		void SetRootConstants(const void* data, uint32_t numDWords);
		
		void PrepareForUse(const D3D12View& view);
		
		void DrawIndexedInstanced(uint32_t indexCount, uint32_t instanceCount, uint32_t startIndexLocation, int32_t baseVertexLocation, uint32_t startInstanceLocation);
		void DrawInstanced(uint32_t vertexCount, uint32_t instanceCount, uint32_t startVertexLocation, uint32_t startInstanceLocation);
		
		void Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ);
		
		PassType GetCurrentPassType() const { return m_currentActivePassType; }
		
		bool IsClosed() const { return m_cmdListClosed; }
		bool IsRootSignatureBound() const { return m_bindlessBound; }
		void InvalidateBindlessState() { m_bindlessBound = false; }
		
		ID3D12GraphicsCommandList* GetList() const { return m_cmdList; }
		D3D12_COMMAND_LIST_TYPE GetType() const { return m_dxType; }
		
	private:
		D3D12CommandList(D3D12Device& device, D3D12_COMMAND_LIST_TYPE type = D3D12_COMMAND_LIST_TYPE_DIRECT);
		void BindBindless();
		void ResetRenderState();
		void BindGraphicsPSO();
		void BindComputePSO();
		friend class D3D12Device;
		
		D3D12Device& m_device;

		bool m_cmdListClosed;
		bool m_hasExecuted;
		ID3D12GraphicsCommandList* m_cmdList;
		ID3D12CommandAllocator* m_allocator;
		D3D12_COMMAND_LIST_TYPE m_dxType;

		D3D12_RT_FORMAT_ARRAY m_colorTargetFormats{};
		DXGI_FORMAT m_depthStencilFormat = DXGI_FORMAT_UNKNOWN;

		bool m_bindlessBound = false;

		enum class PSOBindState
		{
			Unset, Set, Bound
		};

		PSOBindState m_graphicsPSOBound = PSOBindState::Unset;
		GraphicsPSOInfo m_currentPSO;
		PSOBindState m_computePSOBound = PSOBindState::Unset;
		ComputePSOInfo m_currentComputePSO;

		PassType m_currentActivePassType = PassType::None;
		std::string m_passName;
	};
}
