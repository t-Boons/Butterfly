#pragma once

namespace Butterfly
{
	class GraphBuilder;
	struct SceneData;
	struct ViewData;
	
	struct ShadowMapPass
	{
	};

	class ShadowRenderPipelineStage
	{
	public:
		static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData);
	};
}
