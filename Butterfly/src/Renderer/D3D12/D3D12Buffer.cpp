#include "Renderer/D3D12/D3D12Buffer.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"

namespace Butterfly
{
    namespace Utils
    {
        inline const D3D12_INDEX_BUFFER_VIEW IndexBufferViewFromBuffer(const StructuredBuffer& buffer)
        {
            BF_PROFILE_EVENT();

            D3D12_INDEX_BUFFER_VIEW view;
            view.BufferLocation = buffer.GetHWResource()->GetGPUVirtualAddress();
            view.SizeInBytes = buffer.GetNumBytes();
            view.Format = DXGI_FORMAT_R32_UINT;
            return view;
        }
    }

    StructuredBuffer::StructuredBuffer(D3D12Device& device, const StructuredBufferDesc& bufferDesc)
        : m_device(device), m_srv(nullptr), m_desc(bufferDesc)
    {
        BF_PROFILE_EVENT();

        BF_CORE_ASSERT(!(m_desc.HeapType == HeapType::Default && !m_desc.Data), "StructuredBuffer::StructuredBuffer Structured buffer with HeapType::Default, cannot have its Data be null");

        D3D12_HEAP_TYPE heapType = D3D12_HEAP_TYPE_DEFAULT;

        if (bufferDesc.HeapType == HeapType::Upload) heapType = D3D12_HEAP_TYPE_UPLOAD;
        if (bufferDesc.HeapType == HeapType::Default) heapType = D3D12_HEAP_TYPE_DEFAULT;

        const uint32_t numBytes = bufferDesc.NumElements * bufferDesc.Stride;

        m_resource = MakeScope<D3D12Resource>(
            m_device,
            D3D12ResourceDescription::Buffer(numBytes)
            .HeapType(heapType)
            .InitialState(bufferDesc.HeapType == HeapType::Upload ? D3D12_RESOURCE_STATE_GENERIC_READ : D3D12_RESOURCE_STATE_COMMON)
            .SetName(bufferDesc.DebugName));

        if (bufferDesc.Data)
            UploadData(bufferDesc.Data);

        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.Format = DXGI_FORMAT_UNKNOWN;
        srvDesc.Buffer.FirstElement = 0;
        srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;
        srvDesc.Buffer.StructureByteStride = bufferDesc.Stride;
        srvDesc.Buffer.NumElements = bufferDesc.NumElements;

        m_srv = MakeScope<ShaderResourceView>(m_device, *m_resource, srvDesc);
    }

    void StructuredBuffer::UploadData(const void* data)
    {
        if (m_desc.HeapType == HeapType::Upload)
        {
            Write(data, GetNumBytes());
            return;
        }

        D3D12Resource uploadResource(
            m_device,
            D3D12ResourceDescription::Buffer(GetNumBytes())
            .HeapType(D3D12_HEAP_TYPE_UPLOAD)
            .InitialState(D3D12_RESOURCE_STATE_GENERIC_READ)
            .SetName(GetDebugName() + " intermediate upload resource."));
        uploadResource.Write(data, GetNumBytes());

        // Reused buffers can still be in a shader resource state from their last use.
        auto copyList = m_device.CreateCommandList();
        m_resource->TransitionAll(*copyList, D3D12_RESOURCE_STATE_COPY_DEST);
        copyList->GetList()->CopyResource(m_resource->GetHWResource(), uploadResource.GetHWResource());
        m_resource->TransitionAll(*copyList, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
        copyList->Close();

        auto& queue = m_device.GetQueue(QueueType::Direct);
        queue.Execute(*copyList);
        queue.FlushQueue();
    }

    std::string StructuredBuffer::GetDebugName() const
    {
        return GetResource().GetDebugName();
    }

    StructuredBuffer::~StructuredBuffer()
    {
        BF_PROFILE_EVENT()
        m_srv.reset();
        m_resource.reset();
    }

    void StructuredBuffer::Write(const void* src, uint32_t numBytes, uint32_t offset)
    {
        m_resource->Write(src, numBytes, offset);
    }

     D3D12Resource& StructuredBuffer::GetResource() const
    {
        return *m_resource;
    }

    ID3D12Resource2* StructuredBuffer::GetHWResource() const
    {
        return m_resource->GetHWResource();
    }

    const ShaderResourceView& StructuredBuffer::GetSRV() const
    {
        BF_CORE_ASSERT(m_srv != nullptr, "%s", "Buffer does not have an SRV");
        return *m_srv;
    }


    // IndexBuffer

    IndexBuffer::IndexBuffer(D3D12Device& device, const void* src, uint32_t numElements, DXGI_FORMAT format, const std::string& resourceTag)
        : m_numElements(numElements), m_device(device)
    {
        BF_PROFILE_EVENT();

        uint32_t bytesPerElement = 0;
        switch (format)
        {
        case DXGI_FORMAT_R32_UINT: bytesPerElement = 4;                 break;
        case DXGI_FORMAT_R16_UINT: bytesPerElement = 2;                 break;
        default: BF_CORE_LOG_CRITICAL("%s", "Invalid IndexBuffer format.");    break;
        }

        const uint32_t numBytes = bytesPerElement * numElements;

        D3D12Resource* uploadResource = new D3D12Resource(
            device,
            D3D12ResourceDescription::Buffer(numBytes)
            .HeapType(D3D12_HEAP_TYPE_UPLOAD)
            .InitialState(D3D12_RESOURCE_STATE_COPY_SOURCE)
            .Flags(D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE)
            .SetName(resourceTag + " intermediate upload resource.")
            );

        uploadResource->Write(src, numBytes);


        m_resource = new D3D12Resource(
            device,
            D3D12ResourceDescription::Buffer(numBytes)
            .HeapType(D3D12_HEAP_TYPE_DEFAULT)
            .Flags(D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE)
            .SetName(resourceTag)
            .InitialState(D3D12_RESOURCE_STATE_COMMON)
            );

        ScopePtr<D3D12CommandList> copyList = m_device.CreateCommandList(D3D12_COMMAND_LIST_TYPE_COPY);

        m_resource->TransitionAll(*copyList, D3D12_RESOURCE_STATE_COPY_DEST);
        copyList->GetList()->CopyResource(m_resource->GetHWResource(), uploadResource->GetHWResource());
        copyList->Close();
        m_device.GetQueue(QueueType::Copy).Execute(*copyList);
        m_device.GetQueue(QueueType::Copy).FlushQueue();

        ScopePtr<D3D12CommandList> transitionList = m_device.CreateCommandList();
        m_resource->TransitionAll(*transitionList, D3D12_RESOURCE_STATE_INDEX_BUFFER);

        transitionList->Close();
        m_device.GetQueue(QueueType::Direct).Execute(*transitionList);
        m_device.GetQueue(QueueType::Direct).FlushQueue();

        m_view.BufferLocation = m_resource->GetHWResource()->GetGPUVirtualAddress();
        m_view.SizeInBytes = numBytes;
        m_view.Format = format;

        FREE(uploadResource);
    }

    IndexBuffer::~IndexBuffer()
    {
        BF_PROFILE_EVENT()

            FREE(m_resource);
    }


    // ConstantBuffer

    ConstantBuffer::ConstantBuffer(D3D12Device& device, uint32_t numBytes, const std::string& resourceTag)
        : m_numBytes(0), m_mappedData(nullptr), m_cbv(nullptr), m_device(device)
    {
        BF_PROFILE_EVENT();

        const uint32_t alignedSize = Align256(numBytes);
		m_numBytes = alignedSize;
        m_resource = MakeScope<D3D12Resource>(
            device,
            D3D12ResourceDescription::Buffer(alignedSize)
            .HeapType(D3D12_HEAP_TYPE_UPLOAD)
            .InitialState(D3D12_RESOURCE_STATE_COMMON)
            .SetName(resourceTag));

        m_mappedData = static_cast<uint8_t*>(m_resource->Map());

        m_cbv = MakeScope<UniformBufferView>(m_device, *m_resource, alignedSize, 0);
    }

    ConstantBuffer::~ConstantBuffer()
    {
        BF_PROFILE_EVENT();

        m_cbv.reset();
        m_resource.reset();
    }

    const UniformBufferView& ConstantBuffer::GetCBV() const
    {
        return *m_cbv;
    }

    void ConstantBuffer::Write(const void* src, uint32_t numBytes, uint32_t offset)
    {
        BF_CORE_ASSERT(offset + numBytes <= m_numBytes, "Not enough space in uniform buffer to write data.");
        memcpy(static_cast<void*>(m_mappedData + offset), src, numBytes);
    }

    void ConstantBuffer::Write(const std::vector<uint8_t>& data, uint32_t offset)
    {
        Write(data.data(), static_cast<uint32_t>(data.size()), offset);
    }
}
