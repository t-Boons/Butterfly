#pragma once
#include "Butterfly.hpp"

namespace Butterfly
{
	class DebugRendererPass
	{
	public:
		static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData);
	};
}