#pragma once
#include "Core/Common.hpp"
#include "Graph.hpp"
#include "Pass.hpp"

namespace Butterfly
{
	class D3D12CommandList;
	class Texture;
	class StructuredBuffer;
	struct TextureDesc;
	struct StructuredBufferDesc;
	class GraphTransientResourceCache;
	class GraphBuilder;
	
	struct PassMarkerScope
	{
		PassMarkerScope(GraphBuilder& builder, const std::string& name);
		~PassMarkerScope();
		GraphBuilder& Builder;
		std::string Name;
	};
	
	class GraphBuilder : private NonCopyable
	{
	public:
		GraphBuilder(GraphTransientResourceCache& initializer);
		~GraphBuilder();

		void BeginGPUMarker(const std::string& name);
		void EndGPUMarker();

		template<typename Params>
		Params* CreatePassParams()
		{
			if (!CheckBuilding())
				return nullptr;
			auto* pass = new Pass<Params>();
			auto* params = std::addressof(pass->m_parameters);
			m_pendingPasses.emplace(params, pass);
			return params;
		}

		void AddPass(const std::string& name, std::function<void(D3D12CommandList&)> execute = {});

		template<typename Params>
		void AddPass(const std::string& name, Params* params, std::function<void(const Params&, D3D12CommandList&)> execute)
		{
			BF_PROFILE_EVENT();

			if (!CheckBuilding())
				return;

			const auto pending = m_pendingPasses.find(params);
			auto* pass = pending == m_pendingPasses.end() ? nullptr : dynamic_cast<Pass<Params>*>(pending->second);
			BF_CORE_ASSERT(pass && execute, "AddPass requires unused parameters from this builder and an execution callback.");

			pass->m_name = name;
			pass->m_execute = std::move(execute);
			m_graph->m_passes.push_back(pass);
			m_pendingPasses.erase(pending);
		}

		Texture* CreateTransientTexture(const TextureDesc& desc, const std::string& debugName);
		StructuredBuffer* CreateTransientStructuredBuffer(const StructuredBufferDesc& desc, const std::string& debugName);

		void AddBlitPass(const std::string& name, class Texture& src, class Texture& dst, uint32_t srcSlice, uint32_t dstSlice);

		// The caller owns the returned graph.
		const Graph* Compile();

	private:
		bool CheckBuilding() const;
		void AddCommandPass(const std::string& name, std::function<void(D3D12CommandList&)> execute, bool useMarker);

		Graph* m_graph;
		std::unordered_map<const void*, PassBase*> m_pendingPasses;
		size_t m_openGPUMarkers = 0;
	};
}
