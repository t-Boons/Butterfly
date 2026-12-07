#include "Renderer/RenderPipeline/ColorSpaceCorrectionPass.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/Graph/GraphBuilder.hpp"
#include "Renderer/Scene.hpp"
#include "Renderer/View.hpp"

namespace Butterfly
{
	void ColorSpaceCorrectionPass::AddPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData, ColorSpace colorSpace)
	{
		struct CCPassData
		{
		};

		BF_PROFILE_EVENT()

		TextureDesc desc;
		desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
		desc.Width = viewData.Size.x;
		desc.Height = viewData.Size.y;
		desc.ViewTypes = TextureDesc::ViewType::ShaderResource | TextureDesc::ViewType::RenderTargetable;
		desc.DebugName = "ColorCorrected_CompositeRenderTarget";

		Texture* compCopy = builder.CreateTransientTexture(HASH("CompositeRenderTarget"), desc);

		CCPassData* data = builder.AllocParameters<CCPassData>();
		builder.AddPass<CCPassData>("ColorspaceCorrectionPass", [colorSpace, &viewData, compCopy](const CCPassData& data, D3D12CommandList& list)
			{
				RasterPassStartInfo info;
				info.RenderTargetLoadOp = LoadOP::Load;
				info.RenderTarget = compCopy;
				list.StartRenderPass(info, "ColorspaceCorrectionPass");

				list.SetViewport(RenderViewport::FromTexture(*compCopy));

				GraphicsPSOInfo pso;
				pso.Rasterizer.CullMode = D3D12_CULL_MODE_NONE;
				pso.VertexShader = D3D12Device::GetOrCreateShader("Fullscreen_vert.hlsl");
				pso.PixelShader = D3D12Device::GetOrCreateShader("CopyToSRGB_frag.hlsl");
				pso.DepthStencil.EnableDepth = false;

				list.SetGraphicsPSO(pso);

				viewData.ColorTarget->Resource().TransitionAll(list, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
				ShaderVariableBuilder(list)
					.Add(viewData.ColorTarget->SRV(SRVTextureViewInfo::Texture2D()))
					.Add(static_cast<int>(colorSpace))
					.Submit();

				list.DrawInstanced(6, 1, 0, 0);

				list.EndRenderPass();

				GraphicsCommands::Blit(list, *compCopy, *viewData.ColorTarget, 0, 0);
			});
	}
}
