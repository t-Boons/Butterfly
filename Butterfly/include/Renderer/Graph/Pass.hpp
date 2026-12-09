#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
	class D3D12CommandList;

	class PassBase : private NonCopyable
	{
	public:
		virtual ~PassBase() = default;
		const std::string& GetName() const { return m_name; }

	protected:
		PassBase() = default;
		PassBase(const std::string& name, bool useMarker) : m_name(name), m_useMarker(useMarker) {}
		virtual void Execute(D3D12CommandList& cmdList) = 0;

	private:
		friend class Graph;
		friend class GraphBuilder;
		std::string m_name;
		bool m_useMarker = true;
	};

	class EmptyPass : public PassBase
	{
	public:
		EmptyPass(const std::string& name, std::function<void(D3D12CommandList&)> execute, bool useMarker)
			: PassBase(name, useMarker), m_execute(std::move(execute))
		{
		}

	private:
		void Execute(D3D12CommandList& cmdList) override
		{
			BF_PROFILE_EVENT();
			if (m_execute)
			{
				m_execute(cmdList);
			}
		}

		std::function<void(D3D12CommandList&)> m_execute;
	};

	template<typename Params>
	class Pass final : public PassBase
	{
	private:
		friend class GraphBuilder;

		void Execute(D3D12CommandList& cmdList) override
		{
			BF_PROFILE_EVENT();
			m_execute(m_parameters, cmdList);
		}

		Params m_parameters{};
		std::function<void(const Params&, D3D12CommandList&)> m_execute;
	};
}
