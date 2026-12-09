#include "Renderer/RenderPipeline/DebugLinesPass.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/Graph/GraphBuilder.hpp"
#include "Renderer/Scene.hpp"
#include "Renderer/View.hpp"

namespace Butterfly
{
    void DebugLinesPass::AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData)
    {
        builder.AddPass("DebugRenderer", [&viewData, &sceneData](D3D12CommandList &list)
            {
				BF_PROFILE_EVENT_DYNAMIC("Debug lines pass");

				RasterPassStartInfo info;
				info.RenderTarget = viewData.ColorTarget.get();
				info.DepthStencil = viewData.DepthTarget.get();
				info.DepthStencilLoadOp = LoadOP::Load;
				info.RenderTargetLoadOp = LoadOP::Load;
				list.StartRenderPass(info, "DebugRenderer");

				list.SetViewport(RenderViewport::FromTexture(*viewData.ColorTarget));

				GraphicsPSOInfo psoInfo;
				psoInfo.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
				psoInfo.DepthStencil.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
				psoInfo.DepthStencil.BlendStates[0].EnableBlending = true;
				psoInfo.Rasterizer.CullMode = D3D12_CULL_MODE_BACK;
				auto* shader = D3D12Device::GetOrCreateCombinedShader("DebugLines_vs_ps.hlsl");
				psoInfo.VertexShader = shader->GetVertexShader();
				psoInfo.PixelShader = shader->GetPixelShader();
				list.SetGraphicsPSO(psoInfo);

				ShaderVariableBuilder(list)
					.Add(viewData.GetCameraDataBuffer().GetCBV())
					.Add(sceneData.GetDebugLineBuffer().GetSRV())
					.Submit();

				list.DrawInstanced(sceneData.GetDebugLineBuffer().GetNumWritten(), 1, 0, 0);

				list.EndRenderPass();
            });
    }
}
