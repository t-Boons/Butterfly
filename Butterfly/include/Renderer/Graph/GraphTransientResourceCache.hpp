#pragma once
#include "Renderer/D3D12/D3D12Buffer.hpp"
#include "Renderer/D3D12/D3D12Texture.hpp"

namespace Butterfly
{
    class GraphTransientResourceCache : private NonCopyable
    {
    public:
        void ResetUsage();
        void Flush();

        Texture& GetTexture(const TextureDesc& desc, const std::string& debugName);
        StructuredBuffer& GetBuffer(const StructuredBufferDesc& desc, const std::string& debugName);

    private:
        struct TextureEntry
        {
            TextureDesc Desc;
            ScopePtr<Texture> Resource;
            bool IsInUse = false;
        };

        struct BufferEntry
        {
            StructuredBufferDesc Desc;
            ScopePtr<StructuredBuffer> Resource;
            bool IsInUse = false;
        };

        std::vector<TextureEntry> m_textureResources;
        std::vector<BufferEntry> m_bufferResources;
    };
}
