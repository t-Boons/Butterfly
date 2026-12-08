#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
	class D3D12CommandList;
	class D3D12Device;
	class DebugRenderer;
	class ForwardRenderer;
	class GraphTransientResourceCache;
	class ImGUIRenderer;
	class Texture;
	class GraphBuilder;

	class Renderer : private NonCopyable
	{
	public:
		Renderer();
		~Renderer();

		void Render();

		ForwardRenderer& GetForwardRenderer() const { return *m_forwardRenderer; }
		ImGUIRenderer& GetImGUIRenderer() const { return *m_imGUIRenderer; }
		DebugRenderer& GetDebugRenderer() const { return *m_debugRenderer; }

	private:
		void ValidateOutputTexture();
		void UploadStagingBuffers(GraphBuilder& builder);
		void CopyToBackBuffer(GraphBuilder& builder);

		uint32_t m_frameIndex = 0;
		PerFrame<uint64_t> m_fenceValues{};
		PerFrame<ScopePtr<D3D12CommandList>> m_commandLists;
		PerFrame<ScopePtr<GraphTransientResourceCache>> m_graphResources;
		ScopePtr<Texture> m_outputTexture;
		ScopePtr<ImGUIRenderer> m_imGUIRenderer;
		ScopePtr<DebugRenderer> m_debugRenderer;
		ScopePtr<ForwardRenderer> m_forwardRenderer;
	};
}
