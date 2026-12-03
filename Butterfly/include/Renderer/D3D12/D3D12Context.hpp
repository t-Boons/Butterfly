#pragma once
#include "D3D12Common.hpp"
#include "Core/WindowEvents.hpp"

#define BUFFER_COUNT 2

namespace Butterfly
{
	class Window;
	class Texture;
	class D3D12Resource;
	class D3D12CommandList;
	class D3D12Fence;
	class D3D12Device;
	class RenderTargetView;

	class GraphicsContext : private NonCopyable
	{
	public:
		GraphicsContext(D3D12Device& device,Window& window);
		~GraphicsContext();

		RenderTargetView& GetBackBufferRTV();

		void RecordCopyToBackBuffer(Texture& toDisplay, D3D12CommandList& cmdList);
		void Present();
		void Resize(uint32_t width, uint32_t height);

		bool VSync;

	public:
		void CreateContext();
		void FreeContext();

		IDXGISwapChain4* m_swapChain;
		D3D12Resource* m_backBufferResources[BUFFER_COUNT];
		RefPtr<RenderTargetView> m_backBufferRTV[BUFFER_COUNT];
		bool m_ctxInitialized;

		HWND m_hwnd;
		uint32_t m_width;
		uint32_t m_height;
		uint32_t m_frameIndex;
		uint32_t m_backBufferIndex;

		D3D12Device& m_device;

		EventReceiver<WindowResizeEvent> m_windowResizeReceiver;
	};
}
