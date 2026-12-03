#include "Renderer/StagingBuffer.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"

namespace Butterfly
{
    StagingTextureBuffer::StagingTextureBuffer(D3D12Device& device, const StagingTextureBufferDesc &desc)
        : m_desc(desc)
    {
        BF_CORE_ASSERT(!desc.Data.empty(), "Data is null");
        BF_CORE_ASSERT(desc.Destination.get(), "Destination texture is null");
        BF_CORE_ASSERT(desc.Data.size() == desc.Destination->Width() * desc.Destination->Height() * GetBytesPerPixel(desc.Destination->Format()), "Data size does not match total size of the texture");

        D3D12_RESOURCE_DESC texDesc = CD3DX12_RESOURCE_DESC::Tex2D( desc.Destination->Format(), desc.Destination->Width(), desc.Destination->Height(), 1, 1);
        uint64_t totalSize = 0;

        D3D12Device::Get().GetDevice().GetCopyableFootprints(&texDesc, 0, 1, 0, &m_footprint, &m_numRows, &m_rowSize, &totalSize);

        m_resource = MakeScope<D3D12Resource>(
            device,
            D3D12ResourceDescription::Buffer(totalSize)
                .HeapType(D3D12_HEAP_TYPE_UPLOAD)
                .InitialState(D3D12_RESOURCE_STATE_COPY_SOURCE)
                .SetName("Staging Buffer"));

        const uint32_t srcRowPitch = m_desc.Destination->Width() * GetBytesPerPixel(m_desc.Destination->Format());

        void* mapped = m_resource->Map();
        const uint8_t *src = static_cast<const uint8_t *>(desc.Data.data());
        for (uint32_t y = 0; y < m_numRows; ++y)
        {
            memcpy(static_cast<uint8_t*>(mapped) + m_footprint.Offset + y * m_footprint.Footprint.RowPitch, src + y * srcRowPitch, m_rowSize);
        }

        m_resource->Unmap();
    }

    void StagingTextureBuffer::Upload(D3D12Device& device, const StagingTextureBufferDesc& desc)
    {
        ScopePtr<StagingTextureBuffer> stagingBuffer = ScopePtr<StagingTextureBuffer>(new StagingTextureBuffer(device, desc));
        m_stagingTextureBuffers.push({std::move(stagingBuffer)});
    }

    D3D12Resource& StagingTextureBuffer::Resource()
    {
        return *m_resource;
    }

    const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& StagingTextureBuffer::GetFootprint() const
    {
        return m_footprint;
    }


    StagingBuffer::StagingBuffer(D3D12Device& device, const StagingBufferDesc &desc)
        : m_desc(desc)
    {
        BF_CORE_ASSERT(desc.Destination.get(), "Destination buffer is null");
        BF_CORE_ASSERT(desc.Data.size() == desc.Destination->NumBytes(), "Data size does not match total size of the buffer");

        m_buffer = MakeScope<D3D12Resource>(
            device,
            D3D12ResourceDescription::Buffer(desc.Destination->NumBytes())
                .HeapType(D3D12_HEAP_TYPE_UPLOAD)
                .InitialState(D3D12_RESOURCE_STATE_COPY_SOURCE)
                .SetName("Staging Buffer"));

        m_buffer->Write(desc.Data.data(), desc.Destination->NumBytes(), 0);
    }

    void StagingBuffer::Upload(D3D12Device& device, const StagingBufferDesc& desc)
    {
        ScopePtr<StagingBuffer> stagingBuffer = ScopePtr<StagingBuffer>(new StagingBuffer(device, desc));
        m_stagingBuffers.push({std::move(stagingBuffer)});
    }
}
