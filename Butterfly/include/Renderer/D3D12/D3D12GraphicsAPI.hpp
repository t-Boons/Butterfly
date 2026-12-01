#pragma once
#include "D3D12Common.hpp"
#include "Renderer/GraphicsAPI.hpp"
#include "D3D12Types.hpp"

namespace Butterfly
{
	class D3D12CommandQueue;
	class D3D12DescriptorAllocatorCbvSrvUav;
	class D3D12DescriptorAllocatorSampler;
	class D3D12DescriptorAllocatorRtv;
	class D3D12DescriptorAllocatorDsv;

	class D3D12GraphicsAPI : public GraphicsAPI
	{
	public:
		D3D12GraphicsAPI() = default;
		~D3D12GraphicsAPI();

		ID3D12Device4* Device() const { return m_device; }
		IDXGIFactory7* Factory() const { return m_factory; }

		D3D12CommandQueue& Queue(QueueType type) const;
		D3D12DescriptorAllocatorCbvSrvUav& DescriptorAllocatorSrvCbvUav() const;
		D3D12DescriptorAllocatorSampler& DescriptorAllocatorSampler() const;
		D3D12DescriptorAllocatorRtv& DescriptorAllocatorRtv() const;
		D3D12DescriptorAllocatorDsv& DescriptorAllocatorDsv() const;

		ID3D12RootSignature* BindlessRootSignature() const { return m_bindlessRootSignature; }
	
		IDxcCompiler3* ShaderCompiler() const { return m_shaderCompiler; }
		IDxcUtils* ShaderUtils() const { return m_utils; }

		template <typename T>
		void DeferRelease(T &&object)
		{
			static_assert(!std::is_lvalue_reference_v<T>, "Use std::move when releasing");

			DeferredRelease releaseObject;
			releaseObject.Object = std::make_shared<std::decay_t<T>>(std::forward<T>(object));
			releaseObject.FenceValue = _LastSignaledValue() + 1;
			m_deferredReleaseQueue.push_back(releaseObject);
		}

		template <typename T>
		void DeferReleaseCom(T*& ptr)
		{
			static_assert(std::is_base_of_v<IUnknown, T>, "DeferReleaseCom only works on COM objects");
			if (!ptr)
				return;

			Microsoft::WRL::ComPtr<T> owned;
			owned.Attach(ptr);
			ptr = nullptr;
			DeferRelease(std::move(owned));
		}

		void ProcessDeferredDeletion();
		void FlushDeferredDeletion();

	protected:
		virtual void _Init(bool enableDebug) override;
		uint64_t _LastSignaledValue() const;

		struct DeferredRelease
		{
			std::shared_ptr<void> Object;
			uint64_t FenceValue;
		};
		std::deque<DeferredRelease> m_deferredReleaseQueue;

		ID3D12Device4* m_device;
		IDXGIFactory7* m_factory;

		D3D12CommandQueue* m_queues[static_cast<uint32_t>(QueueType::Num)];
		D3D12DescriptorAllocatorCbvSrvUav*	m_descriptorAllocatorSrvCbvUav;
		D3D12DescriptorAllocatorRtv*			m_descriptorAllocatorsRtv;
		D3D12DescriptorAllocatorDsv*			m_descriptorAllocatorsDsv;
		D3D12DescriptorAllocatorSampler*		m_descriptorAllocatorsSampler;

		ID3D12RootSignature* m_bindlessRootSignature;

		IDxcCompiler3* m_shaderCompiler;
		IDxcUtils* m_utils;
	};

	inline D3D12GraphicsAPI* D3D12API()
	{
		return reinterpret_cast<D3D12GraphicsAPI*>(Graphics);
	}
}
