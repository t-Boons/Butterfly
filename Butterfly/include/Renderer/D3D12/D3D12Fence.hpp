#pragma once
#include "D3D12Common.hpp"

namespace Butterfly
{
	class D3D12CommandQueue;
	class D3D12Device;
	
	class D3D12Fence : private NonCopyable
	{
	public:
		D3D12Fence(D3D12Device& device);
		~D3D12Fence();

		uint64_t Signal(const D3D12CommandQueue& queue, uint64_t value);
		void WaitForValue(uint64_t value);
		uint64_t GetCompletedValue() const { return m_fence->GetCompletedValue(); };

	private:
		ID3D12Fence* m_fence;
		HANDLE m_fenceEvent;
	};
}
