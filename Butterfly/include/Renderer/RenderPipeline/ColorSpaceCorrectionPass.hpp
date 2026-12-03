#pragma once
#include "Renderer/Types.hpp"

namespace Butterfly
{
	class GraphBuilder;
	struct SceneData;
	struct ViewData;

	class ColorSpaceCorrectionPass
	{
	public:
		static void AddPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData, ColorSpace colorSpace);
	};
}
