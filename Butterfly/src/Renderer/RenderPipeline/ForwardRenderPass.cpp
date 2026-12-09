#include "Renderer/RenderPipeline/ForwardRenderPass.hpp"

#include "Renderer/SharedRenderResources.hpp"
#include "Renderer/Scene.hpp"
#include "Renderer/View.hpp"

#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/Graph/GraphBuilder.hpp"

namespace Butterfly
{
	void ForwardRenderPass::AddPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData)
	{
		builder.AddPass("Forward Model",
			[&viewData, &sceneData](D3D12CommandList& list)
			{
				BF_PROFILE_EVENT_DYNAMIC("Forward Model pass");

				RasterPassStartInfo info;
				info.RenderTarget = viewData.ColorTarget.get();
				info.DepthStencil = viewData.DepthTarget.get();
				info.RenderTargetLoadOp = LoadOP::Load;
				info.DepthStencilLoadOp = LoadOP::Load;

				list.StartRenderPass(info, "Forward Model Pass");

				GraphicsCommands::SetFullscreenViewportAndRect(list, info.RenderTarget->GetWidth(), info.RenderTarget->GetHeight());

				GraphicsPSOInfo psoInfo;
				psoInfo.DepthStencil.EnableDepth = true;
				psoInfo.Rasterizer.CullMode = D3D12_CULL_MODE_BACK;
				auto* shader = D3D12Device::GetOrCreateCombinedShader("Forward_vs_ps.hlsl", {{"USE_PCSS_SHADOWS"}, {"OUTPUT_LIT"}});
				psoInfo.VertexShader = shader->GetVertexShader();
				psoInfo.PixelShader = shader->GetPixelShader();

				list.SetGraphicsPSO(psoInfo);

				for (const RenderObject& renderObject : viewData.CulledRenderObjects)
				{
					MeshAsset* mesh = renderObject.MeshAsset;

					list.SetIndexBuffer(*mesh->GPUIndices);

					ShaderVariableBuilder(list)
					.Add(viewData.GetFrameDataBuffer().GetCBV())

					.Add(renderObject.ModelDataArrayIndex)
					.Add(renderObject.ModelDataArrayIndex)
					.Add(sceneData.GetMaterialLibrary().GetMaterialIndex(renderObject.SubMesh.Material.GetID()))

					.Add(sceneData.SkyEnviroment.Color ? sceneData.SkyEnviroment.Color->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex() : -1)
					.Add(sceneData.SkyEnviroment.Irradiance ? sceneData.SkyEnviroment.Irradiance->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex() : -1)
					.Add(sceneData.SkyEnviroment.Prefilter ? sceneData.SkyEnviroment.Prefilter->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex() : -1)
					.Add(SharedRenderResources::Get().GetBRDFLUT().GetSRV(SRVTextureViewInfo::Texture2D()))

					.Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearClamp()))
					.Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearBorder()))
					.Add(D3D12Device::GetOrCreateSampler(SamplerComparisonDesc::LinearMipPointBorder(D3D12_COMPARISON_FUNC_LESS_EQUAL)))
					.Submit();

					list.DrawIndexedInstanced(renderObject.SubMesh.IndexCount, 1, renderObject.SubMesh.IndexOffset, 0, 0);
				}

				list.EndRenderPass();
			});
	}
}
