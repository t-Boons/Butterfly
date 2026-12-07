#include "Renderer/RenderPipeline/ForwardRenderPass.hpp"
#include "Renderer/Renderer.hpp"

#include "Renderer/SharedRenderResources.hpp"
#include "Renderer/RenderPipeline/SkyboxPass.hpp"
#include "Renderer/Scene.hpp"
#include "Renderer/View.hpp"

#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/Graph/GraphBuilder.hpp"

namespace Butterfly
{
	void ForwardRenderPass::AddPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData)
	{
		struct ForwardRenderer {};
		ForwardRenderer* params = builder.AllocParameters<ForwardRenderer>();

		int skyboxTextureViewIndex = -1;
		int irradianceTextureViewIndex = -1;
		int prefilterTextureViewIndex = -1;
		if (SkyboxPassParams* skyboxParams = builder.GetPassData<ForwardRenderer, SkyboxPassParams>())
		{
			if (skyboxParams->SkyboxTexture)
			{
				skyboxTextureViewIndex = skyboxParams->SkyboxTexture->SRV(SRVTextureViewInfo::Cubemap()).GetViewIndex();
				irradianceTextureViewIndex = skyboxParams->IrradianceTexture->SRV(SRVTextureViewInfo::Cubemap()).GetViewIndex();
				prefilterTextureViewIndex = skyboxParams->PrefilterTexture->SRV(SRVTextureViewInfo::Cubemap()).GetViewIndex();
			}
		}

		builder.AddPass<ForwardRenderer>("Forward Model",
			[&viewData, &sceneData, skyboxTextureViewIndex, irradianceTextureViewIndex, prefilterTextureViewIndex](const ForwardRenderer& params, D3D12CommandList& list)
			{
				BF_PROFILE_EVENT_DYNAMIC("Forward Model pass");

				RasterPassStartInfo info;
				info.RenderTarget = viewData.ColorTarget.get();
				info.DepthStencil = viewData.DepthTarget.get();
				info.RenderTargetLoadOp = LoadOP::Load;
				info.DepthStencilLoadOp = LoadOP::Load;

				list.StartRenderPass(info, "Forward Model Pass");

				GraphicsCommands::SetFullscreenViewportAndRect(list, info.RenderTarget->Width(), info.RenderTarget->Height());

				GraphicsPSOInfo psoInfo;
				psoInfo.DepthStencil.EnableDepth = true;
				psoInfo.Rasterizer.CullMode = D3D12_CULL_MODE_BACK;
				psoInfo.VertexShader = D3D12Device::GetOrCreateShader("Forward_vert.hlsl");
				psoInfo.PixelShader = D3D12Device::GetOrCreateShader("Forward_frag.hlsl", {{"USE_PCSS_SHADOWS"}});

				list.SetGraphicsPSO(psoInfo);

				SamplerDesc pcssSamplerDesc;
				pcssSamplerDesc.Desc.Filter = D3D12_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
				pcssSamplerDesc.Desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
				pcssSamplerDesc.Desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
				pcssSamplerDesc.Desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
				pcssSamplerDesc.Desc.MipLODBias = 0.0f;
				pcssSamplerDesc.Desc.MaxAnisotropy = 1;
				pcssSamplerDesc.Desc.ComparisonFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
				pcssSamplerDesc.Desc.BorderColor[0] = 1.0f;
				pcssSamplerDesc.Desc.BorderColor[1] = 1.0f;
				pcssSamplerDesc.Desc.BorderColor[2] = 1.0f;
				pcssSamplerDesc.Desc.BorderColor[3] = 1.0f;
				pcssSamplerDesc.Desc.MinLOD = 0.0f;
				pcssSamplerDesc.Desc.MaxLOD = 0.0f;

				D3D12Sampler& pcssShadowMapSampler = D3D12Device::GetOrCreateSampler(pcssSamplerDesc);

				for (const RenderObject& renderObject : viewData.CulledRenderObjects)
				{
					MeshAsset* mesh = renderObject.MeshAsset;

					list.SetIndexBuffer(*mesh->GPUIndices);

					ShaderVariableBuilder(list)
					.Add(viewData.GetFrameDataBuffer().CBV())

					.Add(renderObject.ModelDataArrayIndex)
					.Add(renderObject.ModelDataArrayIndex)
					.Add(sceneData.GetMaterialLibrary().GetMaterialIndex(renderObject.SubMesh.Material.GetID()))

					.Add(skyboxTextureViewIndex)
					.Add(irradianceTextureViewIndex)
					.Add(prefilterTextureViewIndex)
					.Add(SharedRenderResources::Get().GetBRDFLUT().SRV(SRVTextureViewInfo::Texture2D()))

					.Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearClamp()))
					.Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearBorder()))
					.Add(pcssShadowMapSampler)
					.Submit();

					list.DrawIndexedInstanced(renderObject.SubMesh.IndexCount, 1, renderObject.SubMesh.IndexOffset, 0, 0);
				}

				list.EndRenderPass();
			});
	}
}
