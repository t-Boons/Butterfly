#include "Renderer/D3D12/D3D12Sampler.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/D3D12/D3D12DescriptorAllocator.hpp"

namespace Butterfly
{
	D3D12Sampler::D3D12Sampler(const D3D12_SAMPLER_DESC* desc)
	{
        BF_PROFILE_EVENT();

        const D3D12_SAMPLER_DESC* samplerDesc = desc;
		m_viewIndex = D3D12Device::Get().GetDescriptorAllocatorSampler().CreateSampler(samplerDesc);
	}

	D3D12Sampler::~D3D12Sampler()
	{
		D3D12Device::Get().GetDescriptorAllocatorSampler().FreeHandle(m_viewIndex);
	}

    D3D12Sampler& SamplerCache::GetOrCreate(const SamplerDesc& desc)
    {
		BF_PROFILE_EVENT();

		uint64_t hash = std::hash<std::string>()(std::string(reinterpret_cast<const char*>(&desc), sizeof(SamplerDesc)));
		auto it = s_samplerCache.find(hash);
		if (it != s_samplerCache.end())
		{
			return *(it->second);
		}
		else
		{
			BF_CORE_LOG_TRACE("Created New Sampler with hash: %llu", hash);
			auto inserted = s_samplerCache.emplace(hash, MakeScope<D3D12Sampler>(&desc.Desc));
			return *inserted.first->second;
		}
    }
}
