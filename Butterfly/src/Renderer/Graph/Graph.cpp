#include "Renderer/Graph/Graph.hpp"
#include "Renderer/Graph/Pass.hpp"
#include "Renderer/D3D12/D3D12CommandList.hpp"

namespace Butterfly
{
	Graph::Graph(GraphTransientResourceCache& initializer)
		: m_resourceInitializer(initializer)
	{
	}

	Graph::~Graph()
	{
		for (auto* pass : m_passes)
			delete pass;
	}

	void Graph::Execute(D3D12CommandList& cmdList) const
	{
		BF_PROFILE_EVENT();

		for (auto* pass : m_passes)
		{
			// Explicit marker commands manage their own nesting.
			if (!pass->m_useMarker)
			{
				pass->Execute(cmdList);
				continue;
			}

			{
				std::string msg = "Graph::Execute -> " + pass->GetName();
				BF_PROFILE_EVENT_DYNAMIC(msg.c_str());
				
				cmdList.BeginGPUMarker(pass->GetName());
				pass->Execute(cmdList);
				cmdList.EndGPUMarker();
			}
		}
	}
}
