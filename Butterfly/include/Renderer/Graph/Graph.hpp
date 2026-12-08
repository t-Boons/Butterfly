#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
	class PassBase;
	class GraphTransientResourceCache;
	class D3D12CommandList;

	class Graph : private NonCopyable
	{
	public:
		~Graph();

		void Execute(D3D12CommandList& cmdList) const;

	private:
		friend class GraphBuilder;

		explicit Graph(GraphTransientResourceCache& initializer);

		GraphTransientResourceCache& m_resourceInitializer;
		std::vector<PassBase*> m_passes;
	};
}
