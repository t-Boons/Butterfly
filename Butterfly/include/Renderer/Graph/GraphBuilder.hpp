#pragma once
#include "Core/Common.hpp"
#include "Pass.hpp"
#include "Graph.hpp"

namespace Butterfly
{
	class D3D12CommandList;
	class Graph;
	class Texture;
	class StructuredBuffer;
	struct TextureDesc;
	struct StructuredBufferDesc;
	class GraphTransientResourceCache;

	class GraphBuilder : private NonCopyable
	{
	public:
		GraphBuilder(GraphTransientResourceCache& initializer);
		~GraphBuilder();

		template<typename PassType, typename ParamStruct>
		ParamStruct* GetPassData() const;

		template<typename ParamStruct>
		void AddPass(const std::string& name, std::function<void(const ParamStruct&, D3D12CommandList&)>&& exec);

		template<typename ParamStruct>
		ParamStruct* AllocParameters();
			
		Texture* CreateTransientTexture(uint64_t hashName, const TextureDesc& desc);
		StructuredBuffer* CreateTransientStructuredBuffer(uint64_t hashName, const StructuredBufferDesc& desc);

		template<typename ParamStruct>
		bool HasPassType() const;

		const Graph* Create();

	private:
		void SortPasses();
		void CalculateFencePoints();

		template<typename ParamStruct>
		Pass<ParamStruct>* PassFromType() const;


		Graph* m_graph;
		bool m_hasBeenCreated;
	};

	////////////////////
	// Implementation //
	////////////////////

	template<typename PassType, typename ParamStruct>
	inline ParamStruct* GraphBuilder::GetPassData() const
	{
		BF_PROFILE_EVENT();

		static_assert(!std::is_same<PassType, ParamStruct>::value, "PassType and ParamStruct may not be the same type.");

		Pass<ParamStruct>* pass = PassFromType<ParamStruct>();
		if (!pass)
		{
			return nullptr;
		}

		return &pass->m_parameters;
	}


	template<typename ParamStruct>
	inline void GraphBuilder::AddPass(const std::string& name, std::function<void(const ParamStruct&, D3D12CommandList&)>&& exec)
	{
		BF_PROFILE_EVENT();

		PassFromType<ParamStruct>()->m_executeLambda = exec;
		PassFromType<ParamStruct>()->m_name = name;
	}

	template<typename ParamStruct>
	inline ParamStruct* GraphBuilder::AllocParameters()
	{
		BF_PROFILE_EVENT();

		BF_CORE_ASSERT(!HasPassType<ParamStruct>(), "Duplicate pass with ParamStruct: %s", typeid(ParamStruct).name());
		auto* pass = new Pass<ParamStruct>();

		m_graph->PassTypes[typeid(ParamStruct)] = static_cast<uint32_t>(m_graph->Passes.size());
		m_graph->Passes.push_back(pass);

		return &pass->m_parameters;
	}

	template<typename ParamStruct>
	inline Pass<ParamStruct>* GraphBuilder::PassFromType() const
	{
		BF_PROFILE_EVENT();

		if (!HasPassType<ParamStruct>())
		{
			return nullptr;
		}
		return reinterpret_cast<Pass<ParamStruct>*>(m_graph->Passes[m_graph->PassTypes[typeid(ParamStruct)]]);
	}

	template<typename ParamStruct>
	inline bool GraphBuilder::HasPassType() const
	{
		BF_PROFILE_EVENT();

		return m_graph->PassTypes.find(typeid(ParamStruct)) != m_graph->PassTypes.end();
	}
}