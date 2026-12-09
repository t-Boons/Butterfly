#pragma once
#include "D3D12Common.hpp"

namespace Butterfly
{
	class D3D12CommandList;
	class D3D12Fence;
	class D3D12Device;

	class D3D12CommandQueue
	{
	public:
		D3D12CommandQueue(D3D12Device& device, D3D12_COMMAND_LIST_TYPE type, const std::string& resourceTag);
		~D3D12CommandQueue();

		void Execute(uint32_t numLists, ID3D12CommandList* const* lists) const;
		void Execute(D3D12CommandList& list) const;
		void ExecuteImmediately(D3D12CommandList& list);

		void FlushQueue();
		ID3D12CommandQueue* GetD3D12Queue() const { return m_queue; }

		D3D12_COMMAND_LIST_TYPE GetType() const { return m_type; }

		uint64_t GetLastSignaledValue() { return m_fenceValue; }
		uint64_t GetCompletedFenceValue() const;
		uint64_t Signal();

		void AwaitValue(uint64_t value);

	private:
		ID3D12CommandQueue* m_queue;
		ScopePtr<D3D12Fence> m_fence;
		uint64_t m_fenceValue = 0;
		ScopePtr<D3D12Fence> m_immediateFence;
		uint64_t m_immediateFenceValue = 0;
		D3D12_COMMAND_LIST_TYPE m_type;
	};
}

