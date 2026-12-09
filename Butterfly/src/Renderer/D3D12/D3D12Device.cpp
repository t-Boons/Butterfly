#include "Renderer/D3D12/D3D12Device.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Core/Application.hpp"

namespace Butterfly
{
    inline static D3D12_MESSAGE_ID SUPRESSED_WARNINGS[] =
	{
		D3D12_MESSAGE_ID_CLEARRENDERTARGETVIEW_MISMATCHINGCLEARVALUE
	};

	inline static D3D12_MESSAGE_SEVERITY ALLOWED_MESSAGES[] =
	{
		D3D12_MESSAGE_SEVERITY_CORRUPTION,
		D3D12_MESSAGE_SEVERITY_ERROR,
		D3D12_MESSAGE_SEVERITY_WARNING
	};

	static void DebugCallback(D3D12_MESSAGE_CATEGORY, D3D12_MESSAGE_SEVERITY severity,
		D3D12_MESSAGE_ID, const char* desc, void*)
	{
		switch (severity)
		{
		case D3D12_MESSAGE_SEVERITY_INFO:
			BF_CORE_LOG_INFO("D3D12 -> %s", desc);
			break;
		case D3D12_MESSAGE_SEVERITY_WARNING:
			BF_CORE_LOG_WARN("D3D12 -> %s", desc);
			break;
		case D3D12_MESSAGE_SEVERITY_ERROR:
			BF_CORE_LOG_CRITICAL("D3D12 -> %s", desc);
			break;
		case D3D12_MESSAGE_SEVERITY_CORRUPTION:
			BF_CORE_LOG_CRITICAL("D3D12 -> %s", desc);
			break;
		default:
			BF_CORE_LOG_ERROR("D3D12 -> %s", desc);
		}
	}

    D3D12Device& D3D12Device::Get()
    {
        return *s_instance;
    }

    ScopePtr<Texture> D3D12Device::CreateTexture(const TextureDesc& desc)
    {
        return ScopePtr<Texture>(new Texture(Get(), desc));
    }

    ScopePtr<D3D12CommandList> D3D12Device::CreateCommandList(D3D12_COMMAND_LIST_TYPE type)
    {
        return ScopePtr<D3D12CommandList>(new D3D12CommandList(Get(), type));
    }

    ScopePtr<StructuredBuffer> D3D12Device::CreateStructuredBuffer(const StructuredBufferDesc& desc)
    {
        return ScopePtr<StructuredBuffer>(new StructuredBuffer(Get(), desc));
    }

    ScopePtr<IndexBuffer> D3D12Device::CreateIndexBuffer(const void* src, uint32_t numElements, DXGI_FORMAT format, const std::string& resourceTag)
    {
        return ScopePtr<IndexBuffer>(new IndexBuffer(Get(), src, numElements, format, resourceTag));
    }

	ScopePtr<ConstantBuffer> D3D12Device::CreateConstantBuffer(uint32_t size, const std::string& resourceTag)
	{
		return ScopePtr<ConstantBuffer>(new ConstantBuffer(Get(), size, resourceTag));
	}

	void D3D12Device::UploadStagingData(const StagingBufferDesc& desc)
	{
		ScopePtr<StagingBuffer> stagingBuffer = ScopePtr<StagingBuffer>(new StagingBuffer(Get(), desc));
		Get().m_stagingBuffers.push_back(std::move(stagingBuffer));
	}

	void D3D12Device::UploadTextureStagingData(const StagingTextureBufferDesc& desc)
	{
		ScopePtr<StagingTextureBuffer> stagingBuffer = ScopePtr<StagingTextureBuffer>(new StagingTextureBuffer(Get(), desc));
		Get().m_stagingTextureBuffers.push_back(std::move(stagingBuffer));
	}

	void D3D12Device::UploadStagingBuffers(D3D12CommandList& commandList)
	{
		for(auto& stagingBuffer : Get().m_stagingBuffers)
		{
			GraphicsCommands::CopyStagingBuffer(commandList, *stagingBuffer);
		}
		Get().m_stagingBuffers.clear();

		for(auto& stagingBuffer : Get().m_stagingTextureBuffers)
		{
			GraphicsCommands::CopyStagingTexture(commandList, *stagingBuffer);
		}
		Get().m_stagingTextureBuffers.clear();
	}

    D3D12Device::D3D12Device(bool enableDebug)
    {
		BF_CORE_LOG_INFO("Initializing D3D12 Device");

        s_instance = this;

		// Enable or disable the debug layer.
		ComPtr<ID3D12Debug6> debugController;
		if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
		{
			if (enableDebug)
			{
				debugController->EnableDebugLayer();
				debugController->SetEnableGPUBasedValidation(TRUE);
			}
			else
			{
				debugController->DisableDebugLayer();
				debugController->SetEnableGPUBasedValidation(FALSE);
			}
		}

		UINT factoryFlags = 0;
		if (enableDebug)
		{
			factoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
		}

		ThrowIfFailed(CreateDXGIFactory2(factoryFlags, IID_PPV_ARGS(&m_factory)));

		// Create the device.
		ComPtr<IDXGIAdapter1> adapter;
		for (UINT adapterIndex = 0; m_factory->EnumAdapters1(adapterIndex, &adapter) != DXGI_ERROR_NOT_FOUND; ++adapterIndex)
		{
			DXGI_ADAPTER_DESC1 desc;
			adapter->GetDesc1(&desc);
			if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
			{
				continue;
			}

			ThrowIfFailed(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&m_device)));

			BF_CORE_LOG_INFO("D3D12 Device info");
			BF_CORE_LOG_INFO("	GPU:  %ls", desc.Description);
			BF_CORE_LOG_INFO("	VRAM: %i MB", static_cast<int>(desc.DedicatedVideoMemory / (1024 * 1024)));
			if (enableDebug) BF_CORE_LOG_WARN("	Debug layer enabled.");

			if (m_device) break;
		}

		D3D12_FEATURE_DATA_D3D12_OPTIONS5 options5{};
		m_device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &options5, sizeof(options5));
		BF_CORE_ASSERT(options5.RaytracingTier != D3D12_RAYTRACING_TIER_NOT_SUPPORTED, "DXR is not supported on this device.");
		BF_CORE_LOG_INFO("	RaytracingTier: D3D12_RAYTRACING_TIER_%d", options5.RaytracingTier); // Device must support DXR.


		// Push debug filters.
		D3D12_INFO_QUEUE_FILTER filter = {};
		filter.DenyList.NumIDs = _countof(SUPRESSED_WARNINGS);
		filter.DenyList.pIDList = SUPRESSED_WARNINGS;
		filter.AllowList.NumSeverities = _countof(ALLOWED_MESSAGES);
		filter.AllowList.pSeverityList = ALLOWED_MESSAGES;

		ComPtr<ID3D12InfoQueue1> infoQueue;
		if (SUCCEEDED(m_device->QueryInterface(IID_PPV_ARGS(&infoQueue))))
		{
			ThrowIfFailed(infoQueue->SetMessageCountLimit(1024));

			infoQueue->PushStorageFilter(&filter);

			auto flag = D3D12_MESSAGE_CALLBACK_FLAG_NONE;
			DWORD cookie = 0;
			void* ctx = nullptr;
			infoQueue->RegisterMessageCallback(&DebugCallback, flag, ctx, &cookie);
		}

		// Allocate descriptor allocators.
		m_descriptorAllocatorSrvCbvUav = MakeScope<D3D12DescriptorAllocatorCbvSrvUav>(*this, 32768);
		m_descriptorAllocatorsRtv = MakeScope<D3D12DescriptorAllocatorRtv>(*this, 64);
		m_descriptorAllocatorsDsv = MakeScope<D3D12DescriptorAllocatorDsv>(*this, 64);
		m_descriptorAllocatorsSampler = MakeScope<D3D12DescriptorAllocatorSampler>(*this, 2048);

		// Allocate queues.
		m_queues[static_cast<uint32_t>(QueueType::Direct)] = MakeScope<D3D12CommandQueue>(*this, DXQueueTypeFromQueueType(QueueType::Direct), "D3D12CommandQueue::DirectQueue");
		m_queues[static_cast<uint32_t>(QueueType::Copy)] = MakeScope<D3D12CommandQueue>(*this, DXQueueTypeFromQueueType(QueueType::Copy), "D3D12CommandQueue::CopyQueue");
		m_queues[static_cast<uint32_t>(QueueType::Compute)] = MakeScope<D3D12CommandQueue>(*this, DXQueueTypeFromQueueType(QueueType::Compute), "D3D12CommandQueue::ComputeQueue");

		// Allocate bindless rootsignature.
		D3D12_ROOT_PARAMETER1 parameters[1] = {};

		parameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
		parameters[0].Descriptor.ShaderRegister = 0;
		parameters[0].Constants.Num32BitValues = 64;
		parameters[0].Constants.RegisterSpace = 0;

		D3D12_VERSIONED_ROOT_SIGNATURE_DESC desc;
		desc.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
		desc.Desc_1_1.NumParameters = _countof(parameters);
		desc.Desc_1_1.pParameters = parameters;
		desc.Desc_1_1.NumStaticSamplers = 0;
		desc.Desc_1_1.pStaticSamplers = 0;
		desc.Desc_1_1.Flags = D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED
			| D3D12_ROOT_SIGNATURE_FLAG_SAMPLER_HEAP_DIRECTLY_INDEXED;

		ComPtr<ID3DBlob> rootSignatureBlob;
		ComPtr<ID3DBlob> errorBlob;
		ThrowIfFailed(D3D12SerializeVersionedRootSignature(&desc, rootSignatureBlob.GetAddressOf(), errorBlob.GetAddressOf()));
		ThrowIfFailed(m_device->CreateRootSignature(0, rootSignatureBlob->GetBufferPointer(), rootSignatureBlob->GetBufferSize(), IID_PPV_ARGS(&m_bindlessRootSignature)));
    
		m_samplerCache = MakeScope<SamplerCache>();
		m_shaderCache = MakeScope<ShaderCache>();
		m_pipelineCache = MakeScope<PipelineCache>();
	}

    ID3D12Device4& D3D12Device::GetDevice()
    {
        return *m_device;
    }

	D3D12CommandQueue& D3D12Device::GetQueue(QueueType type) const
	{
		return *m_queues[static_cast<uint32_t>(type)];
	}

	D3D12DescriptorAllocatorCbvSrvUav& D3D12Device::GetDescriptorAllocatorSrvCbvUav() const
	{
		return *m_descriptorAllocatorSrvCbvUav;
	}

	D3D12DescriptorAllocatorSampler& D3D12Device::GetDescriptorAllocatorSampler() const
	{
		return *m_descriptorAllocatorsSampler;
	}

	D3D12DescriptorAllocatorRtv& D3D12Device::GetDescriptorAllocatorRtv() const
	{
		return *m_descriptorAllocatorsRtv;
	}

	D3D12DescriptorAllocatorDsv& D3D12Device::GetDescriptorAllocatorDsv() const
	{
		return *m_descriptorAllocatorsDsv;
	}

	D3D12Sampler& D3D12Device::GetOrCreateSampler(const SamplerDesc& desc)
	{
		return Get().m_samplerCache->GetOrCreate(desc);
	}

	D3D12Sampler& D3D12Device::GetOrCreateSampler(const SamplerComparisonDesc& desc)
	{
		return Get().m_samplerCache->GetOrCreate(desc);
	}

	Shader* D3D12Device::GetOrCreateShader(const std::string& filePath, const std::vector<ShaderMacro>& macros)
	{
		return &Get().m_shaderCache->GetOrCreate(filePath, macros);
	}

	CombinedShader* D3D12Device::GetOrCreateCombinedShader(const std::string& filePath, const std::vector<ShaderMacro>& macros)
	{
		return &Get().m_shaderCache->GetOrCreateCombinedShader(filePath, macros);
	}

	const D3D12Pipeline& D3D12Device::GetOrCreatePipeline(const GraphicsPipelineDesc& desc)
	{
		return Get().m_pipelineCache->GetOrCreatePipeline(desc);
	}

	const D3D12Pipeline& D3D12Device::GetOrCreatePipeline(const ComputePSOInfo& info)
	{
		return Get().m_pipelineCache->GetOrCreatePipeline(info);
	}

	void D3D12Device::ProcessDeferredDeletion()
	{
		BF_PROFILE_EVENT();

		const uint64_t completed = GetQueue(QueueType::Direct).GetCompletedFenceValue();

		m_descriptorAllocatorsDsv->ReleasePendingDescriptors(completed);
		m_descriptorAllocatorsRtv->ReleasePendingDescriptors(completed);
		m_descriptorAllocatorSrvCbvUav->ReleasePendingDescriptors(completed);
		m_descriptorAllocatorsSampler->ReleasePendingDescriptors(completed);

		while (!m_deferredReleaseQueue.empty() && m_deferredReleaseQueue.front().FenceValue <= completed)
		{
			RefPtr<void> object = std::move(m_deferredReleaseQueue.front().Object);
			m_deferredReleaseQueue.pop_front();
			object.reset();
		}
	}

	void D3D12Device::FlushDeferredDeletion()
	{
		BF_PROFILE_EVENT();

		GetQueue(QueueType::Direct).FlushQueue();
		while (!m_deferredReleaseQueue.empty())
		{
			RefPtr<void> object = std::move(m_deferredReleaseQueue.front().Object);
			m_deferredReleaseQueue.pop_front();
			object.reset();
		}
	}

	uint64_t D3D12Device::GetLastSignaledValue() const
	{
		return GetQueue(QueueType::Direct).GetLastSignaledValue();
	}

	D3D12Device::~D3D12Device()
	{
		BF_CORE_LOG_INFO("Shutting down D3D12 Device.");

        while(!m_deferredReleaseQueue.empty())
        {
            RefPtr<void> object = std::move(m_deferredReleaseQueue.front().Object);
            m_deferredReleaseQueue.pop_front();
            object.reset();
        }

		m_samplerCache.reset();
		m_shaderCache.reset();
		m_pipelineCache.reset();

		for (uint32_t i = 0; i < static_cast<uint32_t>(QueueType::Num); i++)
		{
			m_queues[i]->FlushQueue();
		}

		for (uint32_t i = 0; i < static_cast<uint32_t>(QueueType::Num); i++)
		{
			m_queues[i].reset();
		}

		m_descriptorAllocatorSrvCbvUav.reset();
		m_descriptorAllocatorsRtv.reset();
		m_descriptorAllocatorsDsv.reset();
		m_descriptorAllocatorsSampler.reset();

		COM_FREE(m_bindlessRootSignature);
		COM_FREE(m_factory);
		COM_FREE(m_device);

		ComPtr<IDXGIDebug1> dxgiDebug;
		if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&dxgiDebug))))
		{
			dxgiDebug->ReportLiveObjects(DXGI_DEBUG_ALL,
				DXGI_DEBUG_RLO_FLAGS(DXGI_DEBUG_RLO_DETAIL | DXGI_DEBUG_RLO_IGNORE_INTERNAL));
		}
	}
}
