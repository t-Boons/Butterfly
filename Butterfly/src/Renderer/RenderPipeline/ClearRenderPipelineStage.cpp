#include "Renderer/RenderPipeline/ClearRenderPipelineStage.hpp"

#include "Renderer/Scene.hpp"
#include "Renderer/View.hpp"

namespace Butterfly
{
	void ClearRenderPipelineStage::OnRecordPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData)
	{
		struct ClearParams
		{
		};
		const auto params = builder.AllocParameters<ClearParams>();

		builder.AddPass<ClearParams>("Clear Composite Render Target",
			[&](const ClearParams& params, D3D12CommandList& list)
			{
				RasterPassStartInfo info;
				info.RenderTarget = viewData.ColorTarget.get();
				info.DepthStencil = viewData.DepthTarget.get();
				info.ClearColor = m_clearColor;
				info.DepthValue = 1.0f;
				info.DepthStencilLoadOp = LoadOP::Clear;
				info.RenderTargetLoadOp = LoadOP::Clear;
				list.StartRenderPass(info, "Clear Composite Render Target Pass");
				list.EndRenderPass();
			});
	}
}