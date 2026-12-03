#pragma once
#include "Renderer/D3D12/D3D12Common.hpp"

namespace Butterfly
{
    class D3D12Resource;
    class Texture;
    class StructuredBuffer;
    class D3D12Device;

    struct StagingBufferDesc
    {
        std::vector<uint8_t> Data = {};
        RefPtr<StructuredBuffer> Destination;
    };

    struct StagingTextureBufferDesc
    {
        bool GenerateMips = true;
        std::vector<uint8_t> Data = {};
        RefPtr<Texture> Destination;
        uint32_t DestinationArraySlice = 0;
    };

    class StagingTextureBuffer : public NonCopyable
    {
    public:
        static void Upload(D3D12Device& device, const StagingTextureBufferDesc& desc);

        D3D12Resource& Resource();
        const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& GetFootprint() const;
        Texture& GetDestination() const { return *m_desc.Destination; }
        const std::vector<uint8_t>& GetData() const { return m_desc.Data; }
        bool GetGenerateMips() const { return m_desc.GenerateMips; }
        uint32_t GetDestinationArraySlice() const { return m_desc.DestinationArraySlice; }

        ~StagingTextureBuffer() = default;

    private:
        friend class Renderer;
        
        StagingTextureBuffer(D3D12Device& device, const StagingTextureBufferDesc& desc);
    
        inline static std::queue<ScopePtr<StagingTextureBuffer>> m_stagingTextureBuffers;

        StagingTextureBufferDesc m_desc;
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT m_footprint{};
        uint32_t m_numRows = 0;
        uint64_t m_rowSize = 0;
        ScopePtr<D3D12Resource> m_resource;
    };

    class StagingBuffer : public NonCopyable
    {
    public:
        static void Upload(D3D12Device& device, const StagingBufferDesc& desc);

        D3D12Resource& Resource() { return *m_buffer; }
        StructuredBuffer& GetDestination() const { return *m_desc.Destination; }

        ~StagingBuffer() = default;

    private:
        friend class Renderer;

        StagingBuffer(D3D12Device& device, const StagingBufferDesc& desc);

        inline static std::queue<ScopePtr<StagingBuffer>> m_stagingBuffers;

        StagingBufferDesc m_desc;
        ScopePtr<D3D12Resource> m_buffer;
    };
}