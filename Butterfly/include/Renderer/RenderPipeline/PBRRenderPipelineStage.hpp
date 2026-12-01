#pragma once

namespace Butterfly
{
	class GraphBuilder;
	class SceneData;
	class ViewData;

	class ForwardRenderPipelineStage
	{
	public:
		static void AddPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData);
	};
}