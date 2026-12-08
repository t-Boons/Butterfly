#include "Renderer/D3D12/D3D12Context.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Core/Window.hpp"

namespace Butterfly
{
	D3D12GraphicsContext::~D3D12GraphicsContext()
	{
		BF_CORE_LOG_INFO("Destroying D3D12GraphicsContext for window.");
		FreeContext();
	}

	D3D12GraphicsContext::D3D12GraphicsContext(D3D12Device& device, Window& window)
		: m_device(device), m_hwnd(window.GetHWND()), m_ctxInitialized(false), VSync(false)
	{
		BF_CORE_LOG_INFO("Initializing D3D12GraphicsContext for window.");

		RECT rect;
		if (!GetClientRect(m_hwnd, &rect))
		{
			BF_CORE_LOG_CRITICAL("Can not get width and height from Hwnd");
		}
		else
		{
			BF_CORE_LOG_INFO("Got window client rect: %dx%d", rect.right - rect.left, rect.bottom - rect.top);
		}

		Resize(rect.right - rect.left, rect.bottom - rect.top);
		m_frameIndex = m_swapChain->GetCurrentBackBufferIndex();
	}

	void D3D12GraphicsContext::Resize(uint32_t width, uint32_t height)
	{
		BF_PROFILE_EVENT()

		if (!m_ctxInitialized)
		{
			m_width = width;
			m_height = height;
			CreateContext();
			return;
		}

		if (width == m_width && height == m_height)
		{
			return;
		}

		for (uint32_t i = 0; i < BUFFER_COUNT; ++i)
		{
			m_backBufferRTV[i].reset();
			FREE(m_backBufferResources[i]);
		}

		// Makes sure to flush all render commands to the previous backbuffer, and release it immediately.
		m_device.GetQueue(QueueType::Direct).FlushQueue();
		m_device.ProcessDeferredDeletion();

		m_width = width;
		m_height = height;

		ThrowIfFailed(m_swapChain->ResizeBuffers(
			BUFFER_COUNT,
			m_width,
			m_height,
			DXGI_FORMAT_R10G10B10A2_UNORM,
			DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING));

		for (uint32_t i = 0; i < BUFFER_COUNT; ++i)
		{
			ID3D12Resource2* renderTarget;
			ThrowIfFailed(m_swapChain->GetBuffer(i, IID_PPV_ARGS(&renderTarget)));

			m_backBufferResources[i] = new D3D12Resource(m_device, D3D12ResourceDescription::Texture(DXGI_FORMAT_R10G10B10A2_UNORM, m_width, m_height)
				.Flags(D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET)
				.SetName(("BackBuffer: " + std::to_string(i)).c_str())
				.FromSwapchain(renderTarget, D3D12_RESOURCE_STATE_PRESENT));

				

			D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
			rtvDesc.Format = DXGI_FORMAT_R10G10B10A2_UNORM;
			rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
			rtvDesc.Texture2D.MipSlice = 0;
			m_backBufferRTV[i] = MakeScope<RenderTargetView>(m_device,*m_backBufferResources[i], rtvDesc);
		}

		m_backBufferIndex = m_swapChain->GetCurrentBackBufferIndex();

		BF_CORE_LOG_INFO("Resized D3D12GraphicsContext window to: %u x %u", width, height);
	}

	RenderTargetView& D3D12GraphicsContext::GetBackBufferRTV()
	{
		return *m_backBufferRTV[m_backBufferIndex];
	}

	void D3D12GraphicsContext::CreateContext()
	{
		if (m_ctxInitialized)
		{
			BF_CORE_LOG_CRITICAL("D3D12GraphicsContext is already initialized");
			return;
		}

		m_ctxInitialized = true;

		DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
		swapChainDesc.Width = m_width;                      
		swapChainDesc.Height = m_height;                    
		swapChainDesc.Format = DXGI_FORMAT_R10G10B10A2_UNORM;
		swapChainDesc.Stereo = FALSE;
		swapChainDesc.SampleDesc.Count = 1;
		swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		swapChainDesc.BufferCount = BUFFER_COUNT;
		swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		swapChainDesc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;

		IDXGISwapChain1* tempSwapChain;
		ThrowIfFailed(m_device.GetFactory()->CreateSwapChainForHwnd(m_device.GetQueue(QueueType::Direct).D3D12Queue(), m_hwnd, &swapChainDesc, nullptr, nullptr, &tempSwapChain));
		m_swapChain = reinterpret_cast<IDXGISwapChain4*>(tempSwapChain);

		for (uint32_t i = 0; i < BUFFER_COUNT; ++i)
		{
			ID3D12Resource2* renderTarget;
			ThrowIfFailed(m_swapChain->GetBuffer(i, IID_PPV_ARGS(&renderTarget)));

			m_backBufferResources[i] = new D3D12Resource(
				m_device,
				D3D12ResourceDescription::Texture(DXGI_FORMAT_R10G10B10A2_UNORM, m_width, m_height)
				.Flags(D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET)
				.SetName(("BackBuffer: " + std::to_string(i)).c_str())
				.FromSwapchain(renderTarget, D3D12_RESOURCE_STATE_PRESENT));

			D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
			rtvDesc.Format = DXGI_FORMAT_R10G10B10A2_UNORM;
			rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
			rtvDesc.Texture2D.MipSlice = 0;
			m_backBufferRTV[i] = MakeScope<RenderTargetView>(m_device, *m_backBufferResources[i], rtvDesc);
		}
		m_backBufferIndex = m_swapChain->GetCurrentBackBufferIndex();
	}

	void D3D12GraphicsContext::FreeContext()
	{
		if (m_ctxInitialized)
		{
			m_ctxInitialized = false;

			D3D12Device::Get().GetQueue(QueueType::Direct).FlushQueue();

			for (uint32_t i = 0; i < BUFFER_COUNT; i++)
			{
				FREE(m_backBufferResources[i]);
			}

			COM_FREE(m_swapChain);
		}
	}

	void D3D12GraphicsContext::RecordCopyToBackBuffer(Texture& toDisplay, D3D12CommandList& list)
	{
		BF_PROFILE_EVENT()

		if(m_width != toDisplay.Width() || m_height != toDisplay.Height())
		{
			Resize(toDisplay.Width(), toDisplay.Height());
		}

		m_frameIndex++;

		m_backBufferIndex = m_swapChain->GetCurrentBackBufferIndex();

		D3D12Resource& backBuffer = *m_backBufferResources[m_backBufferIndex];

		// Record copy.
		{
			list.BeginGPUMarker("Copy to backbuffer index: " + std::to_string(m_backBufferIndex));

			backBuffer.TransitionAll(list, D3D12_RESOURCE_STATE_COPY_DEST);
			toDisplay.Resource().TransitionAll(list, D3D12_RESOURCE_STATE_COPY_SOURCE);

			D3D12_BOX srcBox = {};
			srcBox.left = 0;
			srcBox.top = 0;
			srcBox.front = 0;
			srcBox.right = m_width;
			srcBox.bottom = m_height;
			srcBox.back = 1;

			D3D12_TEXTURE_COPY_LOCATION destLocation = {};
			destLocation.pResource = backBuffer.HWResource();
			destLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
			destLocation.SubresourceIndex = 0;

			D3D12_TEXTURE_COPY_LOCATION srcLocation = {};
			srcLocation.pResource = toDisplay.Resource().HWResource();
			srcLocation.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
			srcLocation.SubresourceIndex = 0;


			list.List()->CopyTextureRegion(
				&destLocation, 
				0, 0, 0,       
				&srcLocation,  
				&srcBox        
			);

			backBuffer.TransitionAll(list, D3D12_RESOURCE_STATE_PRESENT);
			list.EndGPUMarker();
		}
	}

	void D3D12GraphicsContext::Present()
	{
		BF_PROFILE_EVENT();

		uint32_t flags = DXGI_PRESENT_ALLOW_TEARING;
		uint32_t syncInterval = 0;

		if (VSync)
		{
			flags = 0;
			syncInterval = 1;
		}

		ThrowIfFailed(m_swapChain->Present(syncInterval, flags));
	}
}
