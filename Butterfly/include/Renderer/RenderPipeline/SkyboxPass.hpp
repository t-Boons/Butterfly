#pragma once

namespace Butterfly
{
	class Texture;
	class D3D12CommandList;
	class GraphBuilder;
	struct SceneData;
	struct ViewData;

	struct SkyboxPassParams
	{
		Texture* SkyboxTexture;
		Texture* IrradianceTexture;
		Texture* PrefilterTexture;
	};

	class SkyboxCreationPass
	{
	public:
		static void AddPass(SceneData& sceneData, D3D12CommandList& list);
	};

	class SkyboxPass
	{
	public:
		static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData);
	};
}
