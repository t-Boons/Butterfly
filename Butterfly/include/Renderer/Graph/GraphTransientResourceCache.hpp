#pragma once
#include "Core/Common.hpp"

#define GRAPHRESOURCE_LIFETIME 3

namespace Butterfly
{
    class D3D12Device;
    class Texture;
    class StructuredBuffer;

    struct TextureDesc;
    struct StructuredBufferDesc;

    class GraphTransientResourceCache : private NonCopyable
    {
    public:
        GraphTransientResourceCache(D3D12Device& device);
        ~GraphTransientResourceCache();

        void UpdateLifetimes();
        void Flush();

        Texture& GetTexture(const TextureDesc& desc, uint64_t hashName);
        StructuredBuffer& GetBuffer(const StructuredBufferDesc& desc, uint64_t hashName);

    private:
        struct TextureEntry
        {
            uint32_t Lifetime = 0;
            ScopePtr<Texture> Resource;
            ScopePtr<TextureDesc> Desc;
        };

        struct BufferEntry
        {
            uint32_t Lifetime = 0;
            ScopePtr<StructuredBuffer> Resource;
            ScopePtr<StructuredBufferDesc> Desc;
        };

        struct RetiredTexture
        {
            uint32_t Lifetime = 0;
            ScopePtr<Texture> Resource;
        };

        struct RetiredBuffer
        {
            uint32_t Lifetime = 0;
            ScopePtr<StructuredBuffer> Resource;
        };

        std::unordered_map<uint64_t, TextureEntry> m_textureResources;
        std::unordered_map<uint64_t, BufferEntry> m_bufferResources;

        std::vector<RetiredTexture> m_retiredTextures;
        std::vector<RetiredBuffer> m_retiredBuffers;

        D3D12Device& m_device;
    };
}