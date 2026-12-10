#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
	class GraphBuilder;
	class UniformBufferView;
	struct SceneData;
	struct ViewData;

	class SkyboxPreperationPass
	{
	public:
		static void AddPass(SceneData& sceneData, GraphBuilder &builder);
	};

	class SkyboxPass
	{
	public:
		static void AddPass(GraphBuilder &builder, const SceneData &sceneData, const ViewData &viewData);
	};

	class ShadowRenderPipelineStage
	{
	public:
		static void AddPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData);
	};

	class ForwardRenderPass
	{
	public:
		static void AddPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData);
	};

	class ReflectionProbePass
	{
	public:
		static void AddPass(GraphBuilder &builder, SceneData& sceneData, const UniformBufferView& frameData);
	};

	class DebugLinesPass
	{
	public:
		static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData);
	};
}
