#pragma once
#include "D3D12Common.hpp"
#include "Core/WindowEvents.hpp"

#define BUFFER_COUNT 2

namespace Butterfly
{
	class Window;
	class Texture;
	class D3D12CommandList;
	class D3D12Fence;
	class D3D12Device;
	class RenderTargetView;

	class D3D12GraphicsContext : private NonCopyable
	{
	public:

		D3D12GraphicsContext(D3D12Device& device, Window& window);
		~D3D12GraphicsContext();

		const RenderTargetView& GetBackBufferRTV();

		void RecordCopyToBackBuffer(Texture& toDisplay, D3D12CommandList& cmdList);
		void Present();
		void RecreateBackBuffer(uint32_t width, uint32_t height);
		bool GetHDR() const { return m_hdrRequested; }
		void SetHDR(bool enabled);

		bool VSync = false;

	private:
		static constexpr DXGI_FORMAT HDRSwapChainFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
		static constexpr DXGI_FORMAT SDRSwapChainFormat = DXGI_FORMAT_R8G8B8A8_UNORM;

		void RecreateBackBuffer(uint32_t width, uint32_t height, DXGI_FORMAT format);
		void FreeContext();
		void ReleaseBackBuffers();
		bool DisplaySupportsHDR();

		D3D12Device& m_device;
		HWND m_hwnd;
		ComPtr<IDXGISwapChain4> m_swapChain;
		ScopePtr<Texture> m_backBuffers[BUFFER_COUNT];

		uint32_t m_width = 0;
		uint32_t m_height = 0;
		uint32_t m_backBufferIndex = 0;
		bool m_hdrRequested = false;
		bool m_hdrActive = false;
		bool m_hdrChangePending = false;
		HMONITOR m_hdrMonitor = nullptr;
		bool m_displaySupportsHDR = false;
	};
}
