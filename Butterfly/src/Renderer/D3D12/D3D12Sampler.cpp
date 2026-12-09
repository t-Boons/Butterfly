#include "Renderer/D3D12/D3D12Sampler.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/D3D12/D3D12DescriptorAllocator.hpp"

namespace Butterfly
{
	uint64_t D3D12Sampler::CalculateHash(const D3D12_SAMPLER_DESC& desc)
	{
		const std::hash<float> hashFloat;
		uint64_t hash = 0;
		Utils::SumHash(hash, desc.Filter);
		Utils::SumHash(hash, desc.AddressU);
		Utils::SumHash(hash, desc.AddressV);
		Utils::SumHash(hash, desc.AddressW);
		Utils::SumHash(hash, hashFloat(desc.MipLODBias));
		Utils::SumHash(hash, desc.MaxAnisotropy);
		Utils::SumHash(hash, desc.ComparisonFunc);
		Utils::SumHash(hash, hashFloat(desc.MinLOD));
		Utils::SumHash(hash, hashFloat(desc.MaxLOD));
		for (float channel : desc.BorderColor)
		{
			Utils::SumHash(hash, hashFloat(channel));
		}
		return hash;
	}

	D3D12Sampler::D3D12Sampler(const D3D12_SAMPLER_DESC* desc)
		: m_hash(CalculateHash(*desc))
	{
        BF_PROFILE_EVENT();

		m_viewIndex = D3D12Device::Get().GetDescriptorAllocatorSampler().CreateSampler(desc);
	}

	D3D12Sampler::~D3D12Sampler()
	{
		D3D12Device::Get().GetDescriptorAllocatorSampler().FreeHandle(m_viewIndex);
	}
    D3D12Sampler& SamplerCache::GetOrCreate(const SamplerComparisonDesc& desc)
    {
		BF_PROFILE_EVENT();

		auto it = s_samplerCache.find(D3D12Sampler::CalculateHash(desc.Desc));
		if (it != s_samplerCache.end())
		{
			return *(it->second);
		}
		else
		{
			auto sampler = MakeScope<D3D12Sampler>(&desc.Desc);
			BF_CORE_LOG_TRACE("Created New ComparisonSampler with hash: %llu", sampler->GetHash());
			auto inserted = s_samplerCache.emplace(sampler->GetHash(), std::move(sampler));
			return *inserted.first->second;
		}
    }
    D3D12Sampler& SamplerCache::GetOrCreate(const SamplerDesc& desc)
    {
		BF_PROFILE_EVENT();

		auto it = s_samplerCache.find(D3D12Sampler::CalculateHash(desc.Desc));
		if (it != s_samplerCache.end())
		{
			return *(it->second);
		}
		else
		{
			auto sampler = MakeScope<D3D12Sampler>(&desc.Desc);
			BF_CORE_LOG_TRACE("Created New Sampler with hash: %llu", sampler->GetHash());
			auto inserted = s_samplerCache.emplace(sampler->GetHash(), std::move(sampler));
			return *inserted.first->second;
		}
    }
}
