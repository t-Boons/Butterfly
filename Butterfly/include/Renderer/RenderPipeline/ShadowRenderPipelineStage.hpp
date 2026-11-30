#pragma once
#include "Renderer/RenderPipeline/RenderPipeline.hpp"

namespace Butterfly
{
	class StructuredBuffer;
	struct ShadowMapPass
	{
	};

	class ViewportRenderEvent;
	class ShadowRenderPipelineStage : public IRenderPipelineStage
	{
	public:
		virtual void OnRecordPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData) override;
	};
}
