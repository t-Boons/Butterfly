#include "Renderer/Graph/GraphTransientResourceCache.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"

namespace Butterfly
{
    void GraphTransientResourceCache::ResetUsage()
    {
        for (auto& entry : m_textureResources)
            entry.IsInUse = false;

        for (auto& entry : m_bufferResources)
            entry.IsInUse = false;
    }

    void GraphTransientResourceCache::Flush()
    {
        m_textureResources.clear();
        m_bufferResources.clear();
    }

    Texture& GraphTransientResourceCache::GetTexture(const TextureDesc& desc, const std::string& debugName)
    {
        TextureDesc poolDesc = desc;
        poolDesc.DebugName.clear();
        auto entry = std::find_if(m_textureResources.begin(), m_textureResources.end(), [&](const TextureEntry& candidate)
        {
            return !candidate.IsInUse && candidate.Desc == poolDesc;
        });

        if (entry == m_textureResources.end())
        {
            TextureDesc allocationDesc = desc;
            allocationDesc.DebugName = debugName;
            m_textureResources.push_back({ std::move(poolDesc), D3D12Device::CreateTexture(allocationDesc) });
            entry = std::prev(m_textureResources.end());
        }

        entry->Resource->GetResource().SetName(debugName);
        entry->IsInUse = true;
        return *entry->Resource;
    }

    StructuredBuffer& GraphTransientResourceCache::GetBuffer(const StructuredBufferDesc& desc, const std::string& debugName)
    {
        StructuredBufferDesc poolDesc = desc;
        poolDesc.DebugName.clear();
        poolDesc.Data = nullptr;
        auto entry = std::find_if(m_bufferResources.begin(), m_bufferResources.end(), [&](const BufferEntry& candidate)
        {
            return !candidate.IsInUse && candidate.Desc == poolDesc;
        });

        const bool reused = entry != m_bufferResources.end();
        if (!reused)
        {
            StructuredBufferDesc allocationDesc = desc;
            allocationDesc.DebugName = debugName;
            m_bufferResources.push_back({ std::move(poolDesc), D3D12Device::CreateStructuredBuffer(allocationDesc) });
            entry = std::prev(m_bufferResources.end());
        }

        entry->Resource->GetResource().SetName(debugName);
        if (reused && desc.Data)
        {
            entry->Resource->UploadData(desc.Data);
        }

        entry->IsInUse = true;
        return *entry->Resource;
    }
}
