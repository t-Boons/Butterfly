#include "Renderer/D3D12/D3D12Fence.hpp"
#include "Renderer/D3D12/D3D12CommandQueue.hpp"
#include "Renderer/D3D12/D3D12GraphicsAPI.hpp"

namespace Butterfly
{
	D3D12Fence::D3D12Fence(ID3D12Device* device)
	{
		BF_PROFILE_EVENT();

		ThrowIfFailed(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence)));
		m_fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
		BF_CORE_ASSERT(m_fenceEvent, "Failed to create fence event.");
	}

	D3D12Fence::~D3D12Fence()
	{
		BF_PROFILE_EVENT();
		COM_FREE(m_fence)
		CloseHandle(m_fenceEvent);
	}

	uint64_t D3D12Fence::Signal(const D3D12CommandQueue& queue, uint64_t value)
	{
		BF_PROFILE_EVENT();
		ThrowIfFailed(queue.D3D12Queue()->Signal(m_fence, value));
		return value;
	}

	void D3D12Fence::WaitForValue(uint64_t value)
	{
		BF_PROFILE_EVENT();
		if (GetCompletedValue() < value)
		{
			ThrowIfFailed(m_fence->SetEventOnCompletion(value, m_fenceEvent));
			WaitForSingleObject(m_fenceEvent, INFINITE);
		}
	}
}
