#pragma once

namespace Butterfly
{
	class GraphBuilder;
	class SceneData;
	class ViewData;
	
	struct ShadowMapPass
	{
	};

	class ShadowRenderPipelineStage
	{
	public:
		static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData);
	};
}
