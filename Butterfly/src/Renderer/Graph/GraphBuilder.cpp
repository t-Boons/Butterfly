#include "Renderer/Graph/GraphBuilder.hpp"
#include "Renderer/D3D12/D3D12CommandList.hpp"
#include "Renderer/D3D12/D3D12GraphicsCommands.hpp"
#include "Renderer/Graph/GraphTransientResourceCache.hpp"

namespace Butterfly
{
	PassMarkerScope::PassMarkerScope(GraphBuilder& builder, const std::string& name)
		: Builder(builder), Name(name)
	{
		Builder.BeginGPUMarker(Name);
	}

	PassMarkerScope::~PassMarkerScope()
	{
		Builder.EndGPUMarker();
	}

	GraphBuilder::GraphBuilder(GraphTransientResourceCache& initializer)
		: m_graph(new Graph(initializer))
	{
	}

	GraphBuilder::~GraphBuilder()
	{
		BF_PROFILE_EVENT();

		for (const auto& pending : m_pendingPasses)
			delete pending.second;

		if (m_graph)
		{
			BF_CORE_LOG_WARN("GraphBuilder instance has been deleted without compiling a graph.");
			delete m_graph;
		}
	}

	bool GraphBuilder::CheckBuilding() const
	{
		BF_CORE_ASSERT(m_graph != nullptr, "The graph has already been compiled.");
		return m_graph != nullptr;
	}

	void GraphBuilder::AddPass(const std::string& name, std::function<void(D3D12CommandList&)> execute)
	{
		BF_PROFILE_EVENT();

		AddCommandPass(name, std::move(execute), true);
	}

	void GraphBuilder::AddCommandPass(const std::string& name, std::function<void(D3D12CommandList&)> execute, bool useMarker)
	{
		if (!CheckBuilding())
			return;

		auto& slot = m_graph->m_passes.emplace_back(nullptr);
		slot = new EmptyPass(name, std::move(execute), useMarker);
	}

	void GraphBuilder::BeginGPUMarker(const std::string& name)
	{
		BF_PROFILE_EVENT();

		if (!CheckBuilding())
			return;

		AddCommandPass(name, [name](D3D12CommandList& cmdList)
		{
			cmdList.BeginGPUMarker(name);
		}, false);
		++m_openGPUMarkers;
	}

	void GraphBuilder::EndGPUMarker()
	{
		BF_PROFILE_EVENT();

		if (!CheckBuilding())
			return;

		BF_CORE_ASSERT(m_openGPUMarkers > 0, "EndGPUMarker requires a matching BeginGPUMarker.");
		if (m_openGPUMarkers == 0)
			return;

		AddCommandPass("End GPU Marker", [](D3D12CommandList& cmdList)
		{
			cmdList.EndGPUMarker();
		}, false);
		--m_openGPUMarkers;
	}

	Texture* GraphBuilder::CreateTransientTexture(const TextureDesc& desc, const std::string& debugName)
	{
		BF_PROFILE_EVENT();

		if (!CheckBuilding())
			return nullptr;

		return &m_graph->m_resourceInitializer.GetTexture(desc, debugName);
	}

	StructuredBuffer* GraphBuilder::CreateTransientStructuredBuffer(const StructuredBufferDesc& desc, const std::string& debugName)
	{
		BF_PROFILE_EVENT();

		if (!CheckBuilding())
			return nullptr;

		return &m_graph->m_resourceInitializer.GetBuffer(desc, debugName);
	}

	void GraphBuilder::AddBlitPass(const std::string& name, Texture& src, Texture& dst, uint32_t srcSlice, uint32_t dstSlice)
	{
		BF_PROFILE_EVENT();

		AddPass("Blit: " + name, [&src, &dst, srcSlice, dstSlice](D3D12CommandList& cmdList)
		{
			GraphicsCommands::Blit(cmdList, src, dst, srcSlice, dstSlice);
		});
	}

	const Graph* GraphBuilder::Compile()
	{
		BF_PROFILE_EVENT();

		if (!CheckBuilding())
			return nullptr;

		BF_CORE_ASSERT(m_openGPUMarkers == 0, "Close all GPU marker scopes before compiling the graph.");
		if (m_openGPUMarkers != 0)
			return nullptr;

		auto* graph = m_graph;
		m_graph = nullptr;
		return graph;
	}
}
