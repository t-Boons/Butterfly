#include "Renderer/D3D12/D3D12DescriptorAllocator.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"

namespace Butterfly
{
	D3D12DescriptorAllocator::D3D12DescriptorAllocator(D3D12Device& device, const D3D12_DESCRIPTOR_HEAP_DESC description, const std::wstring& resourceTag)
		: m_desc(description), m_incrementSize(device.GetDevice().GetDescriptorHandleIncrementSize(description.Type))
		, m_device(device)
	{
		BF_PROFILE_EVENT();

		ThrowIfFailed(device.GetDevice().CreateDescriptorHeap(&m_desc, IID_PPV_ARGS(&m_heap)));
		m_heap->SetName(resourceTag.c_str());
		m_nextFreeIndex = 0;
		m_freedDiscriptors.reserve(64);
	}

	uint32_t D3D12DescriptorAllocator::NextFreeHandle()
	{
		BF_PROFILE_EVENT();

		if (!m_freedDiscriptors.empty())
		{
			const uint32_t firstFreedValue = *m_freedDiscriptors.begin();
			m_freedDiscriptors.erase(m_freedDiscriptors.begin());
			return firstFreedValue;
		}

		return m_nextFreeIndex++;
	}

	void D3D12DescriptorAllocator::FreeHandle(uint32_t handle)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(handle <= m_nextFreeIndex, "Discriptor handle index is higher than the existing index.");
		BF_CORE_ASSERT(std::find(m_freedDiscriptors.begin(), m_freedDiscriptors.end(), handle) == m_freedDiscriptors.end(), "Discriptor handle index is higher than the existing index.");

		const uint64_t fence = D3D12Device::Get().GetQueue(QueueType::Direct).GetLastSignaledValue() + 1;
		m_pendingReleases.push_back({ handle, fence });
	}

	void D3D12DescriptorAllocator::ReleasePendingDescriptors(uint64_t fenceValue)
	{
		BF_PROFILE_EVENT();

		auto it = m_pendingReleases.begin();
		while (it != m_pendingReleases.end())
		{
			if (it->FenceValue <= fenceValue)
			{
				m_freedDiscriptors.push_back(it->Handle);
				it = m_pendingReleases.erase(it);
			}
			else
			{
				++it;
			}
		}
	}

	/////////////////////////
	// CbvSrvUav allocator.//
	/////////////////////////

	D3D12DescriptorAllocatorCbvSrvUav::D3D12DescriptorAllocatorCbvSrvUav(D3D12Device& device, const uint32_t numDescriptors)
		: D3D12DescriptorAllocator(
			device,
			D3D12_DESCRIPTOR_HEAP_DESC
			{
				D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
				numDescriptors,
				D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE,
				0 
			}, L"DescriptorAllocatorCbvSrvUav Heap")
	{
	}

	uint32_t D3D12DescriptorAllocatorCbvSrvUav::Allocate()
	{
		BF_PROFILE_EVENT();

		return NextFreeHandle();
	}

	uint32_t D3D12DescriptorAllocatorCbvSrvUav::CreateCbv(uint32_t numBytes, const D3D12Resource& resource, uint32_t offset)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(m_nextFreeIndex < static_cast<uint32_t>(m_desc.NumDescriptors), "Discriptor heap has overflown.");
		BF_CORE_ASSERT(numBytes % 256 == 0, "CBV NumBytes must be 256 byte aligned.");
		BF_CORE_ASSERT(numBytes <= resource.GetBufferDescription().Width,
			"CBV Virtual address overflow. Max NumBytes: %llu Requested NumBytes: %u",
			resource.GetBufferDescription().Width, numBytes);

		D3D12_CONSTANT_BUFFER_VIEW_DESC desc;
		desc.SizeInBytes = numBytes;
		desc.BufferLocation = resource.GetHWResource()->GetGPUVirtualAddress() + offset;

		const uint32_t nextFreeValue = NextFreeHandle();

		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = m_heap->GetCPUDescriptorHandleForHeapStart();
		cpuHandle.ptr += m_incrementSize * nextFreeValue;
		m_device.GetDevice().CreateConstantBufferView(&desc, cpuHandle);
		return nextFreeValue;
	}

	uint32_t D3D12DescriptorAllocatorCbvSrvUav::CreateSrv(const D3D12Resource& resource, const D3D12_SHADER_RESOURCE_VIEW_DESC* description)
	{
		BF_PROFILE_EVENT();


		BF_CORE_ASSERT(m_nextFreeIndex < static_cast<uint32_t>(m_desc.NumDescriptors), "Discriptor heap has overflown.");

		const uint32_t nextFreeValue = Allocate();

		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = GetCpuHandleFromHandle(nextFreeValue);

		m_device.GetDevice().CreateShaderResourceView(resource.GetHWResource(), description, cpuHandle);
		return nextFreeValue;
	}

	uint32_t D3D12DescriptorAllocatorCbvSrvUav::CreateUav(const D3D12Resource& resource, const D3D12_UNORDERED_ACCESS_VIEW_DESC* description)
	{
		BF_PROFILE_EVENT();
		BF_CORE_ASSERT(m_nextFreeIndex < static_cast<uint32_t>(m_desc.NumDescriptors), "Discriptor heap has overflown.");
		const uint32_t nextFreeValue = Allocate();
		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = GetCpuHandleFromHandle(nextFreeValue);
		m_device.GetDevice().CreateUnorderedAccessView(resource.GetHWResource(), nullptr, description, cpuHandle);
		return nextFreeValue;
	}

	D3D12_CPU_DESCRIPTOR_HANDLE D3D12DescriptorAllocatorCbvSrvUav::GetCpuHandleFromHandle(uint32_t handle) const
	{
		BF_PROFILE_EVENT();

		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = m_heap->GetCPUDescriptorHandleForHeapStart();
		cpuHandle.ptr += m_incrementSize * handle;
		return cpuHandle;
	}

	D3D12_GPU_DESCRIPTOR_HANDLE D3D12DescriptorAllocatorCbvSrvUav::GetGpuHandleFromHandle(uint32_t handle) const
	{
		BF_PROFILE_EVENT();

		D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle = m_heap->GetGPUDescriptorHandleForHeapStart();
		gpuHandle.ptr += m_incrementSize * handle;
		return gpuHandle;
	}

	uint32_t D3D12DescriptorAllocatorCbvSrvUav::GetHandleFromGpuHandle(D3D12_GPU_DESCRIPTOR_HANDLE handle) const
	{
		BF_PROFILE_EVENT();
		const uint64_t offset = handle.ptr - m_heap->GetGPUDescriptorHandleForHeapStart().ptr;
		return static_cast<uint32_t>(offset / m_incrementSize);
	}

	uint32_t D3D12DescriptorAllocatorCbvSrvUav::GetHandleFromCpuHandle(D3D12_CPU_DESCRIPTOR_HANDLE handle) const
	{
		BF_PROFILE_EVENT();
		const uint64_t offset = handle.ptr - m_heap->GetCPUDescriptorHandleForHeapStart().ptr;
		return static_cast<uint32_t>(offset / m_incrementSize);
	}

	/////////////////////////
	// Rtv allocator.//
	/////////////////////////

	D3D12DescriptorAllocatorRtv::D3D12DescriptorAllocatorRtv(D3D12Device& device, const uint32_t numDescriptors)
		: D3D12DescriptorAllocator(
			device,
			D3D12_DESCRIPTOR_HEAP_DESC
			{
				D3D12_DESCRIPTOR_HEAP_TYPE_RTV,
				numDescriptors,
				D3D12_DESCRIPTOR_HEAP_FLAG_NONE,
				0
			}, L"DescriptorAllocatorRtv Heap")
	{
	}

	uint32_t D3D12DescriptorAllocatorRtv::CreateRtv(const D3D12Resource& resource, const D3D12_RENDER_TARGET_VIEW_DESC* desc)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(m_nextFreeIndex < static_cast<uint32_t>(m_desc.NumDescriptors), "Discriptor heap buffer has overflown.");

		const uint32_t nextFreeValue = NextFreeHandle();

		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = m_heap->GetCPUDescriptorHandleForHeapStart();
		cpuHandle.ptr += m_incrementSize * nextFreeValue;
		m_device.GetDevice().CreateRenderTargetView(resource.GetHWResource(), desc, cpuHandle);
		return nextFreeValue;
	}

	D3D12_CPU_DESCRIPTOR_HANDLE D3D12DescriptorAllocatorRtv::GetCpuHandleFromRtvHandle(uint32_t handle) const
	{
		BF_PROFILE_EVENT();

		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = m_heap->GetCPUDescriptorHandleForHeapStart();
		cpuHandle.ptr += m_incrementSize * handle;
		return cpuHandle;
	}

	/////////////////////////
	// Dsv allocator.//
	/////////////////////////

	D3D12DescriptorAllocatorDsv::D3D12DescriptorAllocatorDsv(D3D12Device& device, const uint32_t numDescriptors)
		: D3D12DescriptorAllocator(
			device,
			D3D12_DESCRIPTOR_HEAP_DESC
			{
				D3D12_DESCRIPTOR_HEAP_TYPE_DSV,
				numDescriptors,
				D3D12_DESCRIPTOR_HEAP_FLAG_NONE,
				0
			}, L"DescriptorAllocatorDsv Heap")
	{
	}

	uint32_t D3D12DescriptorAllocatorDsv::CreateDsv(const D3D12Resource& resource, const D3D12_DEPTH_STENCIL_VIEW_DESC* desc)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(m_nextFreeIndex < static_cast<uint32_t>(m_desc.NumDescriptors), "Discriptor heap buffer has overflown.");

		const uint32_t nextFreeValue = NextFreeHandle();

		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = m_heap->GetCPUDescriptorHandleForHeapStart();
		cpuHandle.ptr += m_incrementSize * nextFreeValue;
		m_device.GetDevice().CreateDepthStencilView(resource.GetHWResource(), desc, cpuHandle);
		return nextFreeValue;
	}

	D3D12_CPU_DESCRIPTOR_HANDLE D3D12DescriptorAllocatorDsv::GetCpuHandleFromDsvHandle(uint32_t handle) const
	{
		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = m_heap->GetCPUDescriptorHandleForHeapStart();
		cpuHandle.ptr += m_incrementSize * handle;
		return cpuHandle;
	}

	/////////////////////////
	// Sampler allocator.//
	/////////////////////////

	D3D12DescriptorAllocatorSampler::D3D12DescriptorAllocatorSampler(D3D12Device& device, const uint32_t numDescriptors)
		: D3D12DescriptorAllocator(
			device,
			D3D12_DESCRIPTOR_HEAP_DESC
			{
				D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER,
				numDescriptors,
				D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE,
				0
			}, L"DescriptorAllocatorSampler Heap")
	{
	}

	uint32_t D3D12DescriptorAllocatorSampler::CreateSampler(const D3D12_SAMPLER_DESC* desc)
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(m_nextFreeIndex < static_cast<uint32_t>(m_desc.NumDescriptors), "Discriptor heap buffer has overflown.");

		const uint32_t nextFreeValue = NextFreeHandle();

		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = m_heap->GetCPUDescriptorHandleForHeapStart();
		cpuHandle.ptr += m_incrementSize * nextFreeValue;
		m_device.GetDevice().CreateSampler(desc, cpuHandle);
		return nextFreeValue;
	}
}
