#pragma once
#include "D3D12Common.hpp"
#include "D3D12PipelineInfo.hpp"

namespace Butterfly
{
	class D3D12Pipeline : private NonCopyable
	{
	public:
		D3D12Pipeline(const GraphicsPipelineDesc& desc);
		D3D12Pipeline(const ComputePSOInfo& info);
		~D3D12Pipeline();

		ID3D12PipelineState* GetHW() const { return m_pso; }
		uint64_t GetHash() const { return m_hash; }

	private:
		friend class PipelineCache;
		static uint64_t CalculateHash(const GraphicsPipelineDesc& desc);
		static uint64_t CalculateHash(const ComputePSOInfo& info);

		const uint64_t m_hash;
		ID3D12PipelineState* m_pso = nullptr;
	};

	class PipelineCache
	{
	public:
		const D3D12Pipeline& GetOrCreatePipeline(const GraphicsPipelineDesc& desc);
		const D3D12Pipeline& GetOrCreatePipeline(const ComputePSOInfo& info);

		~PipelineCache();
	private:
		std::unordered_map<uint64_t, ScopePtr<D3D12Pipeline>> s_pipelines;
	};
}
