#pragma once

namespace Butterfly
{
	class GraphBuilder;
	class Texture;
	struct SceneData;
	struct ViewData;

	class ForwardRenderPass
	{
	public:
		static void AddPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData);
	};
}