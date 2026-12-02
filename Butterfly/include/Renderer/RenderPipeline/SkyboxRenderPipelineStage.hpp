#pragma once

namespace Butterfly
{
	class Texture;
	class D3D12CommandList;
	class SceneData;
	class GraphBuilder;
	class ViewData;

	struct SkyboxPassParams
	{
		Texture* SkyboxTexture;
		Texture* IrradianceTexture;
		Texture* PrefilterTexture;
	};

	class SkyboxPreperationPass
	{
	public:
		static void AddPass(SceneData& sceneData, D3D12CommandList& list);
	};

	class SkyboxRenderPipelineStage
	{
	public:
		static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData);
	};
}
