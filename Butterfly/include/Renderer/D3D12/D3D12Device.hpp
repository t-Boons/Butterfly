#pragma once
#include "D3D12Common.hpp"
#include "D3D12Types.hpp"
#include "D3D12ShaderMacros.hpp"

namespace Butterfly
{
    class D3D12CommandQueue;
	class D3D12DescriptorAllocatorCbvSrvUav;
	class D3D12DescriptorAllocatorSampler;
	class D3D12DescriptorAllocatorRtv;
	class D3D12DescriptorAllocatorDsv;
	class D3D12CommandList;
    
    class Texture;
    struct TextureDesc;
	class StructuredBuffer;
    struct StructuredBufferDesc;
	class IndexBuffer;
	class ConstantBuffer;

	class StagingBuffer;
	class StagingTextureBuffer;
	struct StagingBufferDesc;
	struct StagingTextureBufferDesc;

	class D3D12Sampler;
	class SamplerCache;
	struct SamplerDesc;
	struct SamplerComparisonDesc;

	class Shader;
	class CombinedShader;
	class ShaderCache;
	struct ShaderMacro;

	class D3D12Pipeline;
	class PipelineCache;
	struct GraphicsPipelineDesc;
	struct ComputePSOInfo;

    class D3D12Device
    {
    public:
        D3D12Device(bool enableDebug);
        ~D3D12Device();

        ID3D12Device4& GetDevice();
        IDXGIFactory7* GetFactory() const { return m_factory; }

		D3D12CommandQueue& GetQueue(QueueType type) const;
		D3D12DescriptorAllocatorCbvSrvUav& GetDescriptorAllocatorSrvCbvUav() const;
		D3D12DescriptorAllocatorSampler& GetDescriptorAllocatorSampler() const;
		D3D12DescriptorAllocatorRtv& GetDescriptorAllocatorRtv() const;
		D3D12DescriptorAllocatorDsv& GetDescriptorAllocatorDsv() const;
		
		ID3D12RootSignature* GetBindlessRootSignature() const { return m_bindlessRootSignature; }
		
        static D3D12Device& Get();

        static ScopePtr<Texture> CreateTexture(const TextureDesc& desc);
        static ScopePtr<D3D12CommandList> CreateCommandList(D3D12_COMMAND_LIST_TYPE type = D3D12_COMMAND_LIST_TYPE_DIRECT);
        static ScopePtr<StructuredBuffer> CreateStructuredBuffer(const StructuredBufferDesc& desc);
        static ScopePtr<IndexBuffer> CreateIndexBuffer(const void* src, uint32_t numElements, DXGI_FORMAT format, const std::string& resourceTag);
		static ScopePtr<ConstantBuffer> CreateConstantBuffer(uint32_t size, const std::string& resourceTag);
		static D3D12Sampler& GetOrCreateSampler(const SamplerDesc& desc);
		static D3D12Sampler& GetOrCreateSampler(const SamplerComparisonDesc& desc);
		static Shader* GetOrCreateShader(const std::string& filePath, const std::vector<ShaderMacro>& macros = {});
		static CombinedShader* GetOrCreateCombinedShader(const std::string& filePath, const std::vector<ShaderMacro>& macros = {});

		static const D3D12Pipeline& GetOrCreatePipeline(const GraphicsPipelineDesc& desc);
		static const D3D12Pipeline& GetOrCreatePipeline(const ComputePSOInfo& info);

		static void UploadStagingData(const StagingBufferDesc& desc);
		static void UploadTextureStagingData(const StagingTextureBufferDesc& desc);

		static void UploadStagingBuffers(D3D12CommandList& commandList);

		template <typename T>
		void DeferRelease(T &&object)
		{
			static_assert(!std::is_lvalue_reference_v<T>, "Use std::move when releasing");

			DeferredRelease releaseObject;
			releaseObject.Object = std::make_shared<std::decay_t<T>>(std::forward<T>(object));
			releaseObject.FenceValue = GetLastSignaledValue() + 1;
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

    private:
		uint64_t GetLastSignaledValue() const;

        inline static D3D12Device* s_instance;

        struct DeferredRelease
		{
			std::shared_ptr<void> Object;
			uint64_t FenceValue;
		};
		std::deque<DeferredRelease> m_deferredReleaseQueue;

		ID3D12Device4* m_device;
		IDXGIFactory7* m_factory;
		ID3D12RootSignature* m_bindlessRootSignature;

		ScopePtr<D3D12CommandQueue> m_queues[static_cast<uint32_t>(QueueType::Num)];
		ScopePtr<D3D12DescriptorAllocatorCbvSrvUav>	m_descriptorAllocatorSrvCbvUav;
		ScopePtr<D3D12DescriptorAllocatorRtv>		m_descriptorAllocatorsRtv;
		ScopePtr<D3D12DescriptorAllocatorDsv>		m_descriptorAllocatorsDsv;
		ScopePtr<D3D12DescriptorAllocatorSampler>	m_descriptorAllocatorsSampler;


		ScopePtr<SamplerCache> m_samplerCache;
		ScopePtr<ShaderCache> m_shaderCache;
		ScopePtr<PipelineCache> m_pipelineCache;

		std::vector<ScopePtr<StagingBuffer>> m_stagingBuffers;
		std::vector<ScopePtr<StagingTextureBuffer>> m_stagingTextureBuffers;
    };
}
