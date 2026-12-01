#include "Renderer/RenderPipeline/DebugRendererPipelineStage.hpp"

namespace Butterfly
{
    void DebugRendererPass::AddPass(GraphBuilder &builder, const SceneData &sceneData, const ViewData &viewData)
    {
        struct DebugRendererPassData
        {
        };

        DebugRendererPassData *data = builder.AllocParameters<DebugRendererPassData>();

        builder.AddPass<DebugRendererPassData>("DebugRenderer", [&sceneData, &viewData](const DebugRendererPassData &data, D3D12CommandList &list)
                                               {
				BF_PROFILE_EVENT_DYNAMIC("Forward Model pass");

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
				psoInfo.VertexShader = ShaderCache::GetOrCreate("DebugLines_vert.hlsl");
				psoInfo.PixelShader = ShaderCache::GetOrCreate("DebugLines_frag.hlsl");
				list.SetGraphicsPSO(psoInfo);

				ShaderVariableBuilder(list)
					.Add(viewData.GetCameraDataBuffer()->CBV())
					.Add(sceneData.Frames.Get(sceneData.FrameIndex).DebugLineBuffer->SRV())
					.Submit();

				list.DrawInstanced(sceneData.Frames.Get(sceneData.FrameIndex).DebugLineBuffer->NumWritten(), 1, 0, 0);

				list.EndRenderPass();
            });
    }
}