#pragma once
#include "D3D12Common.hpp"

namespace Butterfly
{
	class D3D12Resource;
	class D3D12Device;
	struct D3D12PendingDescriptorRelease
	{
		uint32_t Handle;
		uint64_t FenceValue;
	};

	class D3D12DescriptorAllocator : private NonCopyable
	{
	public:
		void FreeHandle(uint32_t handle);
		const ComPtr<ID3D12DescriptorHeap> GetHeap() const { return m_heap; }

		void ReleasePendingDescriptors(uint64_t fenceValue);

	protected:
		D3D12DescriptorAllocator(D3D12Device& device, const D3D12_DESCRIPTOR_HEAP_DESC description, const std::wstring& resourceTag);
		uint32_t NextFreeHandle();

		
		const D3D12_DESCRIPTOR_HEAP_DESC m_desc;
		const uint32_t m_incrementSize;
		ComPtr<ID3D12DescriptorHeap> m_heap;
		
		uint32_t m_nextFreeIndex;
		std::vector<uint32_t> m_freedDiscriptors;
		std::vector<D3D12PendingDescriptorRelease> m_pendingReleases;
		D3D12Device& m_device;
	};


	class D3D12DescriptorAllocatorCbvSrvUav : public D3D12DescriptorAllocator
	{
	public:
		D3D12DescriptorAllocatorCbvSrvUav(D3D12Device& device, const uint32_t numDescriptors);

		uint32_t Allocate();

		uint32_t CreateCbv(uint32_t numBytes, const D3D12Resource& resource, uint32_t offset);
		uint32_t CreateSrv(const D3D12Resource& resource, const D3D12_SHADER_RESOURCE_VIEW_DESC* description);
		uint32_t CreateUav(const D3D12Resource& resource, const D3D12_UNORDERED_ACCESS_VIEW_DESC* description);
	
		D3D12_CPU_DESCRIPTOR_HANDLE GetCpuHandleFromHandle(uint32_t handle) const;
		D3D12_GPU_DESCRIPTOR_HANDLE  GetGpuHandleFromHandle(uint32_t handle) const;
		uint32_t GetHandleFromGpuHandle(D3D12_GPU_DESCRIPTOR_HANDLE handle) const;
		uint32_t GetHandleFromCpuHandle(D3D12_CPU_DESCRIPTOR_HANDLE handle) const;
	};

	class D3D12DescriptorAllocatorRtv : public D3D12DescriptorAllocator
	{
	public:
		D3D12DescriptorAllocatorRtv(D3D12Device& device, const uint32_t numDescriptors);

		uint32_t CreateRtv(const D3D12Resource& buffer, const D3D12_RENDER_TARGET_VIEW_DESC* desc);

		D3D12_CPU_DESCRIPTOR_HANDLE GetCpuHandleFromRtvHandle(uint32_t handle) const;
	};

	class D3D12DescriptorAllocatorDsv : public D3D12DescriptorAllocator
	{
	public:
		D3D12DescriptorAllocatorDsv(D3D12Device& device, const uint32_t numDescriptors);

		uint32_t CreateDsv(const D3D12Resource& buffer, const D3D12_DEPTH_STENCIL_VIEW_DESC* desc);

		D3D12_CPU_DESCRIPTOR_HANDLE GetCpuHandleFromDsvHandle(uint32_t handle) const;
	};

	class D3D12DescriptorAllocatorSampler : public D3D12DescriptorAllocator
	{
	public:
		D3D12DescriptorAllocatorSampler(D3D12Device& device, const uint32_t numDescriptors);

		uint32_t CreateSampler(const D3D12_SAMPLER_DESC* desc);
	};
}
