#pragma once
#include "Core/Common.hpp"
	
namespace Butterfly
{
	enum class ColorSpace : uint32_t
	{
		SRGB,
		GammaApprox,
		Linear
	};

	class GraphBuilder;
	class SceneData;
	class ViewData;
	class ColorspaceCorrectionRenderPipelineStage
	{
	public:
		static void AddPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData, ColorSpace colorSpace);
	};
}