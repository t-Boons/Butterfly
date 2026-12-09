#pragma once
#include "Renderer/D3D12/D3D12Common.hpp"

namespace Butterfly
{
	class D3D12Sampler : private NonCopyable
	{
	public:
		D3D12Sampler(const D3D12_SAMPLER_DESC* desc);
		~D3D12Sampler();

		uint32_t GetViewIndex() const {return m_viewIndex; }
		uint64_t GetHash() const { return m_hash; }

	private:
		friend class SamplerCache;
		static uint64_t CalculateHash(const D3D12_SAMPLER_DESC& desc);

		const uint64_t m_hash;
		uint32_t m_viewIndex;
	};

	class SamplerComparisonDesc
	{
	public:
		SamplerComparisonDesc()
		{
			Desc.Filter = D3D12_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
			Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			Desc.MipLODBias = 0.0f;
			Desc.MaxAnisotropy = 1;
			Desc.ComparisonFunc = D3D12_COMPARISON_FUNC_NONE;
			Desc.BorderColor[0] = 0.0f;
			Desc.BorderColor[1] = 0.0f;
			Desc.BorderColor[2] = 0.0f;
			Desc.BorderColor[3] = 0.0f;
			Desc.MinLOD = 0.0f;
			Desc.MaxLOD = D3D12_FLOAT32_MAX;
		}

		
		static SamplerComparisonDesc LinearClamp(D3D12_COMPARISON_FUNC comparisonFunc)
		{
			SamplerComparisonDesc desc;
			desc.Desc.Filter = D3D12_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
			desc.Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			desc.Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			desc.Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			desc.Desc.ComparisonFunc = comparisonFunc;
			return desc;
		}

		static SamplerComparisonDesc LinearWrap(D3D12_COMPARISON_FUNC comparisonFunc)
		{
			SamplerComparisonDesc desc;
			desc.Desc.Filter = D3D12_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
			desc.Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			desc.Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			desc.Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			desc.Desc.ComparisonFunc = comparisonFunc;
			return desc;
		}

		static SamplerComparisonDesc LinearBorder(D3D12_COMPARISON_FUNC comparisonFunc)
		{
			SamplerComparisonDesc desc;
			desc.Desc.Filter = D3D12_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR;
			desc.Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			desc.Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			desc.Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			desc.Desc.BorderColor[0] = 1.0f;
			desc.Desc.BorderColor[1] = 1.0f;
			desc.Desc.BorderColor[2] = 1.0f;
			desc.Desc.BorderColor[3] = 1.0f;
			desc.Desc.ComparisonFunc = comparisonFunc;
			return desc;
		}

		static SamplerComparisonDesc PointClamp(D3D12_COMPARISON_FUNC comparisonFunc)
		{
			SamplerComparisonDesc desc;
			desc.Desc.Filter = D3D12_FILTER_COMPARISON_MIN_MAG_MIP_POINT;
			desc.Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			desc.Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			desc.Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			desc.Desc.ComparisonFunc = comparisonFunc;
			return desc;
		}

		static SamplerComparisonDesc LinearMipPointBorder(D3D12_COMPARISON_FUNC comparisonFunc, float borderColor = 1.0f)
		{
			SamplerComparisonDesc desc;
			desc.Desc.Filter = D3D12_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
			desc.Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			desc.Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			desc.Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			desc.Desc.BorderColor[0] = borderColor;
			desc.Desc.BorderColor[1] = borderColor;
			desc.Desc.BorderColor[2] = borderColor;
			desc.Desc.BorderColor[3] = borderColor;
			desc.Desc.ComparisonFunc = comparisonFunc;
			return desc;
		}

		D3D12_SAMPLER_DESC Desc = {};
	};

	class SamplerDesc
	{
	public:
		SamplerDesc()
		{
			Desc.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
			Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			Desc.MipLODBias = 0.0f;
			Desc.MaxAnisotropy = 1;
			Desc.ComparisonFunc = D3D12_COMPARISON_FUNC_NONE;
			Desc.BorderColor[0] = 0.0f;
			Desc.BorderColor[1] = 0.0f;
			Desc.BorderColor[2] = 0.0f;
			Desc.BorderColor[3] = 0.0f;
			Desc.MinLOD = 0.0f;
			Desc.MaxLOD = D3D12_FLOAT32_MAX;
		}


		static SamplerDesc LinearClamp()
		{
			SamplerDesc desc;
			desc.Desc.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
			desc.Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			desc.Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			desc.Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			return desc;
		}

		static SamplerDesc LinearWrap()
		{
			SamplerDesc desc;
			desc.Desc.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
			desc.Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			desc.Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			desc.Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
			return desc;
		}

		static SamplerDesc LinearBorder()
		{
			SamplerDesc desc;
			desc.Desc.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
			desc.Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			desc.Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			desc.Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			desc.Desc.BorderColor[0] = 1.0f;
			desc.Desc.BorderColor[1] = 1.0f;
			desc.Desc.BorderColor[2] = 1.0f;
			desc.Desc.BorderColor[3] = 1.0f;
			return desc;
		}

		static SamplerDesc PointClamp()
		{
			SamplerDesc desc;
			desc.Desc.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
			desc.Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			desc.Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			desc.Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
			return desc;
		}

		static SamplerDesc LinearMipPointBorder(float borderColor = 1.0f)
		{
			SamplerDesc desc;
			desc.Desc.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
			desc.Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			desc.Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			desc.Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
			desc.Desc.BorderColor[0] = borderColor;
			desc.Desc.BorderColor[1] = borderColor;
			desc.Desc.BorderColor[2] = borderColor;
			desc.Desc.BorderColor[3] = borderColor;
			return desc;
		}

		SamplerDesc& MinMaxMip(float minLOD, float maxLOD)
		{
			Desc.MinLOD = minLOD;
			Desc.MaxLOD = maxLOD;
			return *this;
		}

		D3D12_SAMPLER_DESC Desc = {};
	};

	class SamplerCache : public NonCopyableNonMoveable
	{
	public:
		D3D12Sampler& GetOrCreate(const SamplerDesc& desc);
		D3D12Sampler& GetOrCreate(const SamplerComparisonDesc& desc);

	private:
		std::unordered_map<uint64_t, ScopePtr<D3D12Sampler>> s_samplerCache;
	};
}
