#pragma once
#include "D3D12Common.hpp"
#include "Renderer/GraphicsAPI.hpp"
#include "D3D12Types.hpp"

namespace Butterfly
{
	class D3D12GraphicsAPI : public GraphicsAPI
	{
	public:
		D3D12GraphicsAPI() = default;
		~D3D12GraphicsAPI();

		ID3D12Device4* Device() const { return m_device; }
		IDXGIFactory7* Factory() const { return m_factory; }

		class D3D12CommandQueue* Queue(QueueType type) const { return m_queues[static_cast<uint32_t>(type)]; }
		class DX12DescriptorAllocatorCbvSrvUav* DescriptorAllocatorSrvCbvUav() const { return m_descriptorAllocatorSrvCbvUav; }
		class DX12DescriptorAllocatorSampler* DescriptorAllocatorSampler() const { return m_descriptorAllocatorsSampler; }
		class DX12DescriptorAllocatorRtv* DescriptorAllocatorRtv() const { return m_descriptorAllocatorsRtv; }
		class DX12DescriptorAllocatorDsv* DescriptorAllocatorDsv() const { return m_descriptorAllocatorsDsv; }

		ID3D12RootSignature* BindlessRootSignature() const { return m_bindlessRootSignature; }
	
		IDxcCompiler3* ShaderCompiler() const { return m_shaderCompiler; }
		IDxcUtils* ShaderUtils() const { return m_utils; }

	protected:
		virtual void _Init(bool enableDebug) override;

		std::queue<std::pair<ID3D12Object*, uint32_t>> m_deferredReleaseQueue;
		ID3D12Device4* m_device;
		IDXGIFactory7* m_factory;

		class D3D12CommandQueue* m_queues[static_cast<uint32_t>(QueueType::Num)];
		class DX12DescriptorAllocatorCbvSrvUav*	m_descriptorAllocatorSrvCbvUav;
		class DX12DescriptorAllocatorRtv*			m_descriptorAllocatorsRtv;
		class DX12DescriptorAllocatorDsv*			m_descriptorAllocatorsDsv;
		class DX12DescriptorAllocatorSampler*		m_descriptorAllocatorsSampler;

		ID3D12RootSignature* m_bindlessRootSignature;

		IDxcCompiler3* m_shaderCompiler;
		IDxcUtils* m_utils;
	};

	inline D3D12GraphicsAPI* D3D12API()
	{
		return reinterpret_cast<D3D12GraphicsAPI*>(Graphics);
	}
}
