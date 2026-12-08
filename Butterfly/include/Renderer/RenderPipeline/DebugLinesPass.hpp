#pragma once

namespace Butterfly
{
	class GraphBuilder;
	struct SceneData;
	struct ViewData;

	class DebugLinesPass
	{
	public:
		static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData);
	};
}
