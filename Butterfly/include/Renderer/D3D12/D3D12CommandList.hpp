#pragma once
#include "D3D12Common.hpp"
#include "Renderer/CommandList.hpp"

namespace Butterfly
{
	class Texture;
	struct GraphicsPSOInfo;
	struct ComputePSOInfo;
	class D3D12View;
	class IndexBuffer;
	class D3D12Device;
	class D3D12CommandList;

	enum class LoadOP
	{
		Load,
		Clear,
	};

	struct RenderViewport
	{
		static RenderViewport FromTexture(const Texture& texture);

		uint32_t Width = 1;
		uint32_t Height = 1;
	};

	struct RasterPassStartInfo
	{
		Texture* RenderTarget = nullptr;
		LoadOP RenderTargetLoadOp = LoadOP::Load;
		glm::vec4 ClearColor = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
		Texture* DepthStencil = nullptr;
		LoadOP DepthStencilLoadOp = LoadOP::Load;
		float DepthValue = 1.0f;
	};

	class D3D12CommandList : public CommandList
	{
	public:
		enum class PassType
		{
			None,
			Raster,
			Compute
		};

		~D3D12CommandList();
		
		virtual void Reset() override;
		virtual void Close() override;
		virtual void BeginGPUMarker(const std::string& str) override;
		virtual void EndGPUMarker() override;
		
		void StartRenderPass(const RasterPassStartInfo& info, const std::string& name);
		void StartComputePass(const std::string& name);
		void EndRenderPass();
		void EndComputePass();
		
		void SetColorTarget(Texture& color, uint32_t slice = 0, uint32_t mip = 0);
		void SetDepthStencilTarget(Texture& depthStencil, uint32_t slice = 0);
		
		void ClearColorTarget(Texture& color, const glm::vec4& clearColor, uint32_t slice = 0, uint32_t sliceCount = 1);
		void ClearDepthStencilTarget(Texture& depthStencil, float depthValue = 1.0f, uint8_t stencilValue = 0, uint32_t slice = 0, uint32_t sliceCount = 1);
		
		void SetGraphicsPSO(const GraphicsPSOInfo& pso);
		void SetComputePSO(const ComputePSOInfo& pso);
		
		void SetIndexBuffer(const IndexBuffer& buffer);
		
		void SetViewport(const RenderViewport& viewport);
		
		void SetRootConstants(const void* data, uint32_t numDWords);
		
		void PrepareForUse(const D3D12View& view);
		
		void DrawIndexedInstanced(uint32_t indexCount, uint32_t instanceCount, uint32_t startIndexLocation, int32_t baseVertexLocation, uint32_t startInstanceLocation);
		void DrawInstanced(uint32_t vertexCount, uint32_t instanceCount, uint32_t startVertexLocation, uint32_t startInstanceLocation);
		
		void Dispatch(uint32_t threadGroupCountX, uint32_t threadGroupCountY, uint32_t threadGroupCountZ);
		
		PassType GetCurrentPassType() const { return m_currentPassType; }
		
		bool IsClosed() const { return m_cmdListClosed; }
		bool IsRootSignatureBound() const { return m_bindlessBound; }
		void InvalidateBindlessState() { m_bindlessBound = false; }
		
		ID3D12GraphicsCommandList* GetList() const { return m_cmdList; }
		D3D12_COMMAND_LIST_TYPE GetType() const { return m_dxType; }
		
	private:
		D3D12CommandList(D3D12Device& device, D3D12_COMMAND_LIST_TYPE type = D3D12_COMMAND_LIST_TYPE_DIRECT);
		friend class D3D12Device;
		
		D3D12Device& m_device;

		bool m_cmdListClosed;
		bool m_hasExecuted;
		ID3D12GraphicsCommandList* m_cmdList;
		ID3D12CommandAllocator* m_allocator;
		D3D12_COMMAND_LIST_TYPE m_dxType;

		std::vector<Texture*> m_colorTexture;
		std::vector<D3D12_CPU_DESCRIPTOR_HANDLE> m_colorTextureView;
		Texture* m_depthStencilTexture = nullptr;
		D3D12_CPU_DESCRIPTOR_HANDLE m_depthStencilView = {};

		bool m_bindlessBound = false;
		bool m_psoBound = false;
		PassType m_currentPassType = PassType::None;
		bool m_passRecording = false;
		std::string m_passName;
	};
}
