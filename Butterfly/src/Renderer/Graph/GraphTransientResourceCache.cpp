#include "Renderer/Graph/GraphTransientResourceCache.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/D3D12/D3D12Texture.hpp"
#include "Renderer/D3D12/D3D12Buffer.hpp"

namespace Butterfly
{
    GraphTransientResourceCache::GraphTransientResourceCache(D3D12Device& device)
        : m_device(device)
    {
    }

    GraphTransientResourceCache::~GraphTransientResourceCache()
    {
        Flush();
    }

    void GraphTransientResourceCache::UpdateLifetimes()
    {
        for (auto it = m_textureResources.begin(); it != m_textureResources.end();)
        {
            if (--it->second.Lifetime == 0)
                it = m_textureResources.erase(it);
            else
                ++it;
        }

        for (auto it = m_bufferResources.begin(); it != m_bufferResources.end();)
        {
            if (--it->second.Lifetime == 0)
                it = m_bufferResources.erase(it);
            else
                ++it;
        }

        std::erase_if(m_retiredTextures, [](RetiredTexture& r) { return --r.Lifetime == 0; });
        std::erase_if(m_retiredBuffers,  [](RetiredBuffer& r)  { return --r.Lifetime == 0; });
    }

    void GraphTransientResourceCache::Flush()
    {
        m_textureResources.clear();
        m_bufferResources.clear();
        m_retiredTextures.clear();
        m_retiredBuffers.clear();
    }

    Texture& GraphTransientResourceCache::GetTexture(const TextureDesc& desc, uint64_t hashName)
    {
        auto it = m_textureResources.find(hashName);
        if (it != m_textureResources.end())
        {
            if (*it->second.Desc == desc)
            {
                it->second.Lifetime = GRAPHRESOURCE_LIFETIME;
                return *it->second.Resource;
            }

            m_retiredTextures.push_back({ GRAPHRESOURCE_LIFETIME, std::move(it->second.Resource) });
        }

        TextureEntry& entry = m_textureResources[hashName];
        entry.Lifetime = GRAPHRESOURCE_LIFETIME;
        entry.Resource = MakeScope<Texture>(m_device, desc);
        entry.Desc = MakeScope<TextureDesc>(desc);
        return *entry.Resource;
    }

    StructuredBuffer& GraphTransientResourceCache::GetBuffer(const StructuredBufferDesc& desc, uint64_t hashName)
    {
        auto it = m_bufferResources.find(hashName);
        if (it != m_bufferResources.end())
        {
            if (*it->second.Desc == desc)
            {
                it->second.Lifetime = GRAPHRESOURCE_LIFETIME;
                return *it->second.Resource;
            }

            m_retiredBuffers.push_back({ GRAPHRESOURCE_LIFETIME, std::move(it->second.Resource) });
        }

        BufferEntry& entry = m_bufferResources[hashName];
        entry.Lifetime = GRAPHRESOURCE_LIFETIME;
        entry.Resource = MakeScope<StructuredBuffer>(m_device, desc);
        entry.Desc = MakeScope<StructuredBufferDesc>(desc);
        return *entry.Resource;
    }
}