#include "Renderer/RenderPipeline/ReflectionProbePass.hpp"
#include "Renderer/Graph/GraphBuilder.hpp"
#include "Renderer/Scene.hpp"
#include "Renderer/View.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/SharedRenderResources.hpp"

namespace Butterfly
{
    void ReflectionProbePass::AddPass(GraphBuilder &builder, SceneData& sceneData, const UniformBufferView& frameData)
    {
        if (sceneData.ReflectionProbeMapCache.empty())
        {
            return;
        }

        builder.AddPass("ReflectionProbePass", [&sceneData, &frameData](D3D12CommandList &list)
            {
                auto& reflectionProbeMap = sceneData.ReflectionProbeMapCache.front();

                RasterPassStartInfo info;
				list.StartRenderPass(info, "Reflection Probe Pass");
                
                list.ClearDepthStencilTarget(*reflectionProbeMap.Depth, 1.0f, 0u, 0, 6);

                if (sceneData.SkyEnviroment.Color)
                {
                    for (uint32_t face = 0; face < 6; ++face)
                        GraphicsCommands::Blit(list, *sceneData.SkyEnviroment.Color, *reflectionProbeMap.Color, face, face);
                }
                else
                {
                    list.ClearColorTarget(*reflectionProbeMap.Color, sceneData.SkyEnviroment.SkyColor, 0, 6);
                }

                GraphicsCommands::SetFullscreenViewportAndRect(list, reflectionProbeMap.Color->GetWidth(), reflectionProbeMap.Color->GetHeight());

				GraphicsPSOInfo psoInfo;
				psoInfo.DepthStencil.EnableDepth = true;
				psoInfo.Rasterizer.CullMode = D3D12_CULL_MODE_BACK;
				auto* shader = D3D12Device::GetOrCreateCombinedShader("ReflectionProbe_vs_ps.hlsl", { {"OUTPUT_LIT"} });
				psoInfo.VertexShader = shader->GetVertexShader();
				psoInfo.PixelShader = shader->GetPixelShader();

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

                for (uint32_t face = 0; face < 6; face++)
                {
                    list.SetColorTarget(*reflectionProbeMap.Color, face);
                    list.SetDepthStencilTarget(*reflectionProbeMap.Depth, face);
				    list.SetGraphicsPSO(psoInfo);

                    for (uint32_t i = 0; i < sceneData.Objects.size(); i++)
                    {
                        const uint32_t objectIndex = i;
                        MeshObject &meshObject = sceneData.Objects[i];
                        MeshAsset *mesh = meshObject.Mesh;

                        list.SetIndexBuffer(*mesh->GPUIndices);

                        for (const MeshAsset::SubMesh &subMesh : mesh->GetSubMeshes())
                        {
                            ShaderVariableBuilder(list)
                                .Add(frameData)

                                .Add(0)
                                .Add(face)

                                .Add(objectIndex)
                                .Add(objectIndex)
                                .Add(sceneData.GetMaterialLibrary().GetMaterialIndex(subMesh.Material.GetID()))

                                .Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearClamp()))
                                .Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearBorder()))
                                .Add(D3D12Device::GetOrCreateSampler(SamplerComparisonDesc::LinearMipPointBorder(D3D12_COMPARISON_FUNC_LESS_EQUAL)))

                                .Add(sceneData.SkyEnviroment.Color ? sceneData.SkyEnviroment.Color->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex() : -1)
                                .Add(sceneData.SkyEnviroment.Irradiance ? sceneData.SkyEnviroment.Irradiance->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex() : -1)
                                .Add(sceneData.SkyEnviroment.Prefilter ? sceneData.SkyEnviroment.Prefilter->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex() : -1)
                                .Add(SharedRenderResources::Get().GetBRDFLUT().GetSRV(SRVTextureViewInfo::Texture2D()))
                            .Submit();

                            list.DrawIndexedInstanced(subMesh.IndexCount, 1, subMesh.IndexOffset, 0, 0);
                        }
                    }
                }

                list.EndRenderPass();
            });
    }
}
