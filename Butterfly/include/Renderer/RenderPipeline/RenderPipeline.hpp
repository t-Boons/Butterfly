#pragma once
#include "Core/Common.hpp"
#include "Renderer/Renderer.hpp"

namespace Butterfly
{
	class GraphBuilder;
	class SceneData;
	class ViewData;

	class IRenderPipelineStage
	{
	public:
		virtual void OnPreRender() {}
		virtual void OnRecordPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData) = 0;
		virtual void OnPostRender() {}
	};

	class RenderPipeline
	{
	public:
		RenderPipeline();

		template<typename T>
		T& RegisterStage()
		{
			if (T* existingStage = TryGetStage<T>())
			{
				BF_CORE_LOG_WARN("RenderPipeline stage already exists: %s", typeid(T).name());
				return *existingStage;
			}
			BF_CORE_LOG_TRACE("Attaching renderpipelinestage: %s", typeid(T).name());
			m_renderPipelineStages.push_back(MakeRef<T>());
			return *DynamicCastRef<T>(m_renderPipelineStages[m_renderPipelineStages.size() - 1]).get();
		}

		template<typename T>
		T* TryGetStage()
		{
			for (const auto& stage : m_renderPipelineStages)
			{
				if (RefPtr<T> castedStage = DynamicCastRef<T>(stage))
				{
					return castedStage.get();
				}
			}
			return nullptr;
		}

		void PreRender();
		void RecordPasses(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData);
		void PostRender();

		void ClearStages();
		void SetDefaultStages();

	private:
		std::vector<RefPtr<IRenderPipelineStage>> m_renderPipelineStages;
	};
}