#include "Renderer/RenderPipeline/RenderPipeline.hpp"
#include "Renderer/RenderPipeline/PBRRenderPipelineStage.hpp"
#include "Renderer/RenderPipeline/SkyboxRenderPipelineStage.hpp"
#include "Renderer/RenderPipeline/ColorspaceCorrectionRenderPipelineStage.hpp"
#include "Renderer/RenderPipeline/ClearRenderPipelineStage.hpp"
#include "Renderer/RenderPipeline/ShadowRenderPipelineStage.hpp"

namespace Butterfly
{
	RenderPipeline::RenderPipeline()
	{
		SetDefaultStages();
	}

	void RenderPipeline::PreRender()
	{
		for (auto& stage : m_renderPipelineStages)
		{
			stage->OnPreRender();
		}
	}
		
	void RenderPipeline::RecordPasses(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData)
	{
		for (auto& stage : m_renderPipelineStages)
		{
			stage->OnRecordPass(builder, sceneData, viewData);
		}
	}

	void RenderPipeline::PostRender()
	{
		for (auto& stage : m_renderPipelineStages)
		{
			stage->OnPostRender();
		}
	}

	void RenderPipeline::ClearStages()
	{
		m_renderPipelineStages.clear();
	}

	void RenderPipeline::SetDefaultStages()
	{
		ClearStages();
		RegisterStage<ClearRenderPipelineStage>();
		RegisterStage<SkyboxRenderPipelineStage>();
		RegisterStage<ShadowRenderPipelineStage>();
		RegisterStage<PBRRenderPipelineStage>();
		RegisterStage<ColorspaceCorrectionRenderPipelineStage>();
	}

}