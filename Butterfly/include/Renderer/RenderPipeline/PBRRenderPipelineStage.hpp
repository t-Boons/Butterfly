#pragma once
#include "Renderer/RenderPipeline/RenderPipeline.hpp"

namespace Butterfly
{
	class ViewportRenderEvent;
	class PBRRenderPipelineStage : public IRenderPipelineStage
	{
	public:
		PBRRenderPipelineStage();
		virtual void OnRecordPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData) override;
	};
}