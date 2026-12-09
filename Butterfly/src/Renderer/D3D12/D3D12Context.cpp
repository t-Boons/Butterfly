#include "Renderer/D3D12/D3D12Context.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Core/Window.hpp"

namespace Butterfly
{
	namespace
	{
		constexpr DXGI_COLOR_SPACE_TYPE SDRColorSpace = DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709;
		constexpr DXGI_COLOR_SPACE_TYPE HDRColorSpace = DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709;
		constexpr UINT SwapChainFlags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
	}

	D3D12GraphicsContext::D3D12GraphicsContext(D3D12Device& device, Window& window)
		: m_device(device), m_hwnd(window.GetHWND())
	{
		BF_CORE_LOG_INFO("Initializing D3D12GraphicsContext for window.");

		RECT rect{};
		if (GetClientRect(m_hwnd, &rect))
		{
			RecreateBackBuffer(static_cast<uint32_t>(rect.right - rect.left), static_cast<uint32_t>(rect.bottom - rect.top));
		}
	}

	D3D12GraphicsContext::~D3D12GraphicsContext()
	{
		BF_CORE_LOG_INFO("Destroying D3D12GraphicsContext for window.");
		FreeContext();
	}

	void D3D12GraphicsContext::SetHDR(bool enabled)
	{
		if (m_hdrRequested != enabled)
		{
			m_hdrRequested = enabled;
			m_hdrChangePending = true;
			m_hdrMonitor = nullptr;
		}
	}

	bool D3D12GraphicsContext::DisplaySupportsHDR()
	{
		const HMONITOR monitor = MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST);
		if (m_hdrMonitor == monitor)
		{
			return m_displaySupportsHDR;
		}

		m_hdrMonitor = monitor;
		m_displaySupportsHDR = false;
		ComPtr<IDXGIAdapter1> adapter;
		for (UINT adapterIndex = 0; ; ++adapterIndex)
		{
			ThrowIfFailed(m_device.GetFactory()->EnumAdapters1(adapterIndex, adapter.ReleaseAndGetAddressOf()));

			ComPtr<IDXGIOutput> output;
			for (UINT outputIndex = 0; ; ++outputIndex)
			{
				ThrowIfFailed(adapter->EnumOutputs(outputIndex, output.ReleaseAndGetAddressOf()));

				ComPtr<IDXGIOutput6> output6;
				ThrowIfFailed(output.As(&output6));

				DXGI_OUTPUT_DESC1 desc{};
				ThrowIfFailed(output6->GetDesc1(&desc));
				if (desc.Monitor == monitor)
				{
					m_displaySupportsHDR = desc.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020;
					return m_displaySupportsHDR;
				}
			}
		}

		return m_displaySupportsHDR;
	}

	void D3D12GraphicsContext::RecreateBackBuffer(uint32_t width, uint32_t height)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(width > 0 && height > 0, "Back buffer dimensions must be greater than zero.");

		const bool enableHDR = m_hdrRequested && DisplaySupportsHDR();
		if (m_swapChain && !m_hdrChangePending && enableHDR == m_hdrActive && width == m_width && height == m_height)
		{
			return;
		}

		RecreateBackBuffer(width, height, enableHDR ? HDRSwapChainFormat : SDRSwapChainFormat);
		if (!m_swapChain && enableHDR)
		{
			BF_CORE_LOG_WARN("HDR swap-chain output is unavailable. Falling back to SDR.");
			m_displaySupportsHDR = false;
			RecreateBackBuffer(width, height, SDRSwapChainFormat);
		}
		m_hdrChangePending = !m_swapChain;
	}

	const RenderTargetView& D3D12GraphicsContext::GetBackBufferRTV()
	{
		return m_backBuffers[m_backBufferIndex]->RTV(RTVTextureViewInfo::Texture2D());
	}

	void D3D12GraphicsContext::RecreateBackBuffer(uint32_t width, uint32_t height, DXGI_FORMAT format)
	{
		const bool hdr = format == HDRSwapChainFormat;
		if (m_swapChain && !m_hdrChangePending && hdr == m_hdrActive)
		{
			ReleaseBackBuffers();
			ThrowIfFailed(m_swapChain->ResizeBuffers(BUFFER_COUNT, width, height, format, SwapChainFlags));
		}
		else
		{
			FreeContext();

			DXGI_SWAP_CHAIN_DESC1 desc{};
			desc.Width = width;
			desc.Height = height;
			desc.Format = format;
			desc.SampleDesc.Count = 1;
			desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
			desc.BufferCount = BUFFER_COUNT;
			desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
			desc.Flags = SwapChainFlags;

			ComPtr<IDXGISwapChain1> swapChain;
			ThrowIfFailed(m_device.GetFactory()->CreateSwapChainForHwnd(m_device.GetQueue(QueueType::Direct).D3D12Queue(), m_hwnd, &desc, nullptr, nullptr, swapChain.GetAddressOf()));

			ComPtr<IDXGISwapChain4> context;
			ThrowIfFailed(swapChain.As(&context));

			const auto colorSpace = hdr ? HDRColorSpace : SDRColorSpace;
			if (hdr)
			{
				UINT support = 0;
				ThrowIfFailed(context->CheckColorSpaceSupport(colorSpace, &support));
				if ((support & DXGI_SWAP_CHAIN_COLOR_SPACE_SUPPORT_FLAG_PRESENT) == 0)
				{
					return;
				}
			}

			const HRESULT colorResult = context->SetColorSpace1(colorSpace);
			ThrowIfFailed(colorResult);
			if (colorResult != S_OK)
			{
				return;
			}
			m_swapChain = std::move(context);
		}

		for (UINT i = 0; i < BUFFER_COUNT; ++i)
		{
			ComPtr<ID3D12Resource2> resource;
			ThrowIfFailed(m_swapChain->GetBuffer(i, IID_PPV_ARGS(resource.GetAddressOf())));
			if (!resource)
			{
				FreeContext();
				return;
			}

			const auto resourceDesc = resource->GetDesc();
			TextureDesc desc;
			desc.Width = static_cast<uint32_t>(resourceDesc.Width);
			desc.Height = resourceDesc.Height;
			desc.Format = resourceDesc.Format;
			desc.ViewTypes = TextureDesc::RenderTargetable;
			desc.DebugName = "BackBuffer: " + std::to_string(i);
			m_backBuffers[i].reset(new Texture(m_device, desc, resource.Get()));
			resource.Detach();
		}

		m_backBufferIndex = m_swapChain->GetCurrentBackBufferIndex();
		m_width = m_backBuffers[0]->Width();
		m_height = m_backBuffers[0]->Height();
		m_hdrActive = hdr;
	}

	void D3D12GraphicsContext::ReleaseBackBuffers()
	{
		for (auto& backBuffer : m_backBuffers)
		{
			backBuffer.reset();
		}
		// Deferred resource releases must finish before DXGI can replace the buffers.
		m_device.GetQueue(QueueType::Direct).FlushQueue();
	}

	void D3D12GraphicsContext::FreeContext()
	{
		if (m_swapChain)
		{
			ReleaseBackBuffers();
			m_swapChain.Reset();
		}
	}

	void D3D12GraphicsContext::RecordCopyToBackBuffer(Texture& toDisplay, D3D12CommandList& list)
	{
		BF_PROFILE_EVENT();
		if (!m_swapChain)
		{
			return;
		}
		m_backBufferIndex = m_swapChain->GetCurrentBackBufferIndex();
		auto& backBuffer = *m_backBuffers[m_backBufferIndex];
		BF_CORE_ASSERT(backBuffer.Width() == toDisplay.Width() && backBuffer.Height() == toDisplay.Height(), "Recreate the back buffer before recording the back-buffer pass.");
		if (backBuffer.Width() != toDisplay.Width() || backBuffer.Height() != toDisplay.Height())
		{
			return;
		}

		if (m_hdrActive && backBuffer.Format() == toDisplay.Format())
		{
			backBuffer.Resource().TransitionAll(list, D3D12_RESOURCE_STATE_COPY_DEST);
			toDisplay.Resource().TransitionAll(list, D3D12_RESOURCE_STATE_COPY_SOURCE);

			const CD3DX12_TEXTURE_COPY_LOCATION dst(backBuffer.Resource().HWResource(), 0);
			const CD3DX12_TEXTURE_COPY_LOCATION src(toDisplay.Resource().HWResource(), 0);
			list.List()->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
		}
		else
		{
			GraphicsCommands::Blit(list, toDisplay, backBuffer, 0, 0, !m_hdrActive);
		}

		backBuffer.Resource().TransitionAll(list, D3D12_RESOURCE_STATE_PRESENT);
	}

	void D3D12GraphicsContext::Present()
	{
		BF_PROFILE_EVENT();
		if (!m_swapChain)
		{
			return;
		}
		const UINT syncInterval = VSync ? 1 : 0;
		const UINT flags = VSync ? 0 : DXGI_PRESENT_ALLOW_TEARING;
		ThrowIfFailed(m_swapChain->Present(syncInterval, flags));
	}
}
