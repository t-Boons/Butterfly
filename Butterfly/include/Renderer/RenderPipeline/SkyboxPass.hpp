#pragma once

namespace Butterfly
{
	class D3D12CommandList;
	class GraphBuilder;
	struct SceneData;
	struct ViewData;

	class SkyboxPreperationPass
	{
	public:
		static void AddPass(SceneData& sceneData, GraphBuilder& builder);
	};

	class SkyboxPass
	{
	public:
		static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData);
	};
}
