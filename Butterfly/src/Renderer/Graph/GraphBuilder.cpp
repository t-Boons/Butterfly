#include "Renderer/Graph/GraphBuilder.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/Graph/GraphTransientResourceCache.hpp"

namespace Butterfly
{
	GraphBuilder::GraphBuilder(GraphTransientResourceCache& initializer)
		: m_graph(new Graph(initializer)), m_hasBeenCreated(false)
	{
	}

    GraphBuilder::~GraphBuilder()
	{
		BF_PROFILE_EVENT();

		if (!m_hasBeenCreated)
		{
			BF_CORE_LOG_WARN("GraphBuilder instance has been deleted without a graph being made.");
			delete m_graph;
		}
	}

	Texture* GraphBuilder::CreateTransientTexture(uint64_t hashName, const TextureDesc& desc)
	{
		return &m_graph->ResourceInitializer.GetTexture(desc, hashName);
	}

	StructuredBuffer* GraphBuilder::CreateTransientStructuredBuffer(uint64_t hashName, const StructuredBufferDesc& desc)
	{
		return &m_graph->ResourceInitializer.GetBuffer(desc, hashName);
	}

    const Graph* GraphBuilder::Create()
	{
		BF_PROFILE_EVENT();

		m_hasBeenCreated = true;
		return m_graph;
	}
}