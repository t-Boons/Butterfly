#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
	class GraphBuilder;
	class ShaderResourceView;
	struct SceneData;
	struct ShadowMapDraw;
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

	class ShadowMapPass
	{
	public:
		static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const std::vector<ShadowMapDraw>& draws,
			const ShaderResourceView& shadowMaps, const char* name);
	};

	class ForwardRenderPass
	{
	public:
		static void AddPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData);
	};

	class ReflectionProbePass
	{
	public:
		static void AddPass(GraphBuilder &builder, SceneData& sceneData, uint32_t probeIndex, uint32_t face);
	};

	class DebugLinesPass
	{
	public:
		static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData);
	};
}
