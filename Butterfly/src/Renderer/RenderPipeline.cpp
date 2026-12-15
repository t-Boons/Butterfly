#include "Renderer/RenderPipeline.hpp"

#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/Graph/GraphBuilder.hpp"
#include "Renderer/Scene.hpp"
#include "Renderer/SharedRenderResources.hpp"
#include "Renderer/ShadowMap.hpp"
#include "Renderer/View.hpp"

namespace Butterfly
{
	void SkyboxPreperationPass::AddPass(SceneData& sceneData, GraphBuilder &builder)
	{
		if(!sceneData.IsEnviromentDirty)
		{
			return;
		}

		if(sceneData.EnviromentSource.Type == EnviromentProxy::Source::None)
		{
			sceneData.SkyEnviroment = {};
		}
		else
		{
			if (sceneData.EnviromentSource.Type == EnviromentProxy::Source::Cubemap)
			{
				std::array<Texture*, 6> textures{};
				uint32_t width = 0, height = 0;
				for (uint32_t i = 0; i < 6; ++i)
				{
					TextureAsset *asset = Application::Get().GetAssetManager().Resolve<TextureAsset>(sceneData.EnviromentSource.Faces[i]);
					if (asset)
					{
						if (asset->Texture)
						{
							textures[i] = asset->Texture.get();
							width = asset->Texture->GetWidth();
							height = asset->Texture->GetHeight();
						}
					}
				}

				if (std::all_of(textures.begin(), textures.end(), [](const Texture *tex)
								{ return !tex; }))
				{
					BF_CORE_LOG_WARN("No valid textures found for skybox cubemap. Skipping load & Unloading.");
					sceneData.SkyEnviroment = {};
					return;
				};

				TextureDesc desc;
				desc.Width = width;
				desc.Height = height;
				desc.ArraySize = 6;
				desc.NumMips = 6;
				desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
				desc.ViewTypes = TextureDesc::ShaderResource | TextureDesc::RenderTargetable;
				desc.Dimension = TextureDimension::Texture2D;
				desc.DebugName = "SkyboxCubemap";

				sceneData.SkyEnviroment.Color = D3D12Device::CreateTexture(desc);

				for (uint32_t i = 0; i < 6; ++i)
				{
					if (!textures[i])
					{
						continue;
					}

					builder.AddBlitPass("BlitSkyboxFace", *textures[i], *sceneData.SkyEnviroment.Color, 0, i);
				}
			}

			if (sceneData.EnviromentSource.Type == EnviromentProxy::Source::HDRI)
			{
				TextureAsset *asset = Application::Get().GetAssetManager().Resolve<TextureAsset>(sceneData.EnviromentSource.HDRI);
				if (!asset || !asset->Texture)
				{
					return;
				}

				const uint32_t cubemapSize = asset->Texture->GetHeight();
				TextureDesc desc;
				desc.Width = cubemapSize;
				desc.Height = cubemapSize;
				desc.ArraySize = 6;
				desc.NumMips = 6;
				desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
				desc.ViewTypes = TextureDesc::ViewType::ShaderResource | TextureDesc::ViewType::UnorderedAccess;
				desc.DebugName = "SkyboxCubemap";
				sceneData.SkyEnviroment.Color = D3D12Device::CreateTexture(desc);

				builder.AddPass("EquirectangularToCubemap", [asset, &sceneData](D3D12CommandList& list)
				{
					GraphicsCommands::EquirectangularToCubemap(list, *asset->Texture, *sceneData.SkyEnviroment.Color);
				});
			}

			TextureDesc irradianceDesc;
			irradianceDesc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
			irradianceDesc.Dimension = TextureDimension::Texture2D;
			irradianceDesc.Width = 32;
			irradianceDesc.Height = 32;
			irradianceDesc.ArraySize = 6;
			irradianceDesc.NumMips = 1;
			irradianceDesc.ViewTypes = TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
			irradianceDesc.DebugName = "SkyboxIrradiance";
			sceneData.SkyEnviroment.Irradiance = D3D12Device::CreateTexture(irradianceDesc);

			TextureDesc prefilterDesc;
			prefilterDesc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
			prefilterDesc.Dimension = TextureDimension::Texture2D;
			prefilterDesc.Width = 256;
			prefilterDesc.Height = 256;
			prefilterDesc.ArraySize = 6;
			prefilterDesc.NumMips = 6;
			prefilterDesc.ViewTypes = TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
			prefilterDesc.DebugName = "SkyboxPrefilter";
			sceneData.SkyEnviroment.Prefilter = D3D12Device::CreateTexture(prefilterDesc);

			builder.AddPass("GenerateEnvMaps", [&sceneData](D3D12CommandList& list)
			{

				for (uint32_t i = 0; i < 6; ++i)
				{
					GraphicsCommands::GenerateMips(list, *sceneData.SkyEnviroment.Color, i);
				}

				GraphicsCommands::GenerateIrradiance(list, *sceneData.SkyEnviroment.Color, *sceneData.SkyEnviroment.Irradiance, 32);
				GraphicsCommands::GeneratePrefilter(list, *sceneData.SkyEnviroment.Color, *sceneData.SkyEnviroment.Prefilter);
			});
		}
	}

	void SkyboxPass::AddPass(GraphBuilder &builder, const SceneData &sceneData, const ViewData &viewData)
	{
		if (!sceneData.SkyEnviroment.Color.get())
		{
			return;
		}

		builder.AddPass("Skybox", [&viewData, &sceneData](D3D12CommandList& list)
			{
				list.StartRasterPass("Skybox Pass");

				list.SetRenderTargets({ .ColorTargets = { viewData.ColorTarget.get() }, .DepthStencilTarget = viewData.DepthTarget.get() });

				list.SetViewport(RenderViewport::FromTexture(*viewData.ColorTarget));

				GraphicsPSOInfo pso;
				pso.Rasterizer.CullMode = D3D12_CULL_MODE_BACK;
				pso.DepthStencil.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
				pso.DepthStencil.WriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
				pso.DepthStencil.EnableDepth = true;
				pso.PixelShader = D3D12Device::GetOrCreateShader("Skybox_ps.hlsl");
				pso.VertexShader = D3D12Device::GetOrCreateShader("Fullscreen_vs.hlsl");
				list.SetGraphicsPSO(pso);

				ShaderVariableBuilder(list)
					.Add(viewData.GetViewDataBuffer().GetCBV())
					.Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearWrap().MinMaxMip(0.0f, 0.0f)))
					.Add(sceneData.SkyEnviroment.Color->GetSRV(SRVTextureViewInfo::Cubemap()))
					.Submit();

				list.DrawInstanced(6, 1, 0, 0);

				list.EndRasterPass();
			});
	}

	void ShadowMapPass::AddPass(GraphBuilder& builder, const SceneData& sceneData, const std::vector<ShadowMapDraw>& draws,
		const ShaderResourceView& shadowMaps, const char* name)
	{
		if (draws.empty())
		{
			return;
		}

		builder.AddPass(name, [&sceneData, &draws, &shadowMaps, name](D3D12CommandList& list)
			{
				list.StartRasterPass(name);

				GraphicsPSOInfo pso;
				pso.Rasterizer.CullMode = D3D12_CULL_MODE_BACK;
				pso.DepthStencil.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
				pso.DepthStencil.WriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
				pso.DepthStencil.EnableDepth = true;
				pso.VertexShader = D3D12Device::GetOrCreateShader("ShadowMap_vs.hlsl");
				list.SetGraphicsPSO(pso);

				for (const auto& draw : draws)
				{
					Texture& depthTexture = *draw.DepthTexture;
					list.SetViewport(RenderViewport::FromTexture(depthTexture));

					for (int slice = 0; slice < draw.Data.NumSlices; ++slice)
					{
						const auto depthSlice = static_cast<uint32_t>(slice);
						list.SetRenderTargets({ .DepthStencilTarget = &depthTexture, .DepthStencilSlice = depthSlice });
						list.ClearRenderTargets({ .DepthStencilTarget = &depthTexture, .Slice = depthSlice });

						for (const auto& renderObject : draw.CulledProxies[slice].Data)
						{
							MeshAsset* mesh = renderObject.MeshAsset;

							list.SetIndexBuffer(*mesh->GPUIndices);
							ShaderVariableBuilder(list)
								.Add(sceneData.GetSceneDataBuffer().GetCBV())
								.Add(mesh->GPUPositions->GetSRV())
								.Add(shadowMaps)
								.Add(static_cast<int>(draw.LightIndex))
								.Add(renderObject.ModelDataArrayIndex)
								.Add(slice)
								.Submit();

							list.DrawIndexedInstanced(renderObject.SubMesh.IndexCount, 1, renderObject.SubMesh.IndexOffset, 0, 0);
						}
					}
				}

				for (const auto& draw : draws)
				{
					draw.DepthTexture->GetResource().TransitionAll(list, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
				}

				list.EndRasterPass();
			});
	}


	void ForwardRenderPass::AddPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData)
	{
		builder.AddPass("Forward Model",
			[&viewData, &sceneData](D3D12CommandList& list)
			{
				list.StartRasterPass("Forward Model Pass");

				list.SetRenderTargets({ .ColorTargets = { viewData.ColorTarget.get() }, .DepthStencilTarget = viewData.DepthTarget.get() });

				GraphicsHelpers::SetFullscreenViewportAndRect(list, viewData.ColorTarget->GetWidth(), viewData.ColorTarget->GetHeight());

				GraphicsPSOInfo psoInfo;
				psoInfo.DepthStencil.EnableDepth = true;
				psoInfo.Rasterizer.CullMode = D3D12_CULL_MODE_BACK;
				auto* shader = D3D12Device::GetOrCreateCombinedShader("Forward_vs_ps.hlsl", {{"USE_PCSS_SHADOWS"}, {"OUTPUT_LIT"}});
				psoInfo.VertexShader = shader->GetVertexShader();
				psoInfo.PixelShader = shader->GetPixelShader();

				list.SetGraphicsPSO(psoInfo);

				for (const RenderProxy& renderObject : viewData.CulledRenderProxies.Data)
				{
					MeshAsset* mesh = renderObject.MeshAsset;

					list.SetIndexBuffer(*mesh->GPUIndices);

					ShaderVariableBuilder(list)
					.Add(sceneData.GetSceneDataBuffer().GetCBV())
					.Add(viewData.GetViewDataBuffer().GetCBV())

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

				list.EndRasterPass();
			});
	}

	void ReflectionProbePass::AddPass(GraphBuilder& builder, SceneData& sceneData, uint32_t probeIndex, uint32_t face)
	{
		const auto& probe = sceneData.ReflectionProbes[probeIndex];
		auto& probeMap = sceneData.ReflectionProbeMapCache.at(probe.ReflectionProbeEntityID);

		CulledRenderProxies culled;
		sceneData.RenderObjectCuller.SetCullingFrustum(sceneData.GetReflectionProbeBuffer().Data[probeIndex].ViewProjection[face]);
		sceneData.RenderObjectCuller.FetchCulledRenderProxies(culled);

		builder.AddPass("Reflection Probe", [&sceneData, &probeMap, culled = std::move(culled), probeIndex, face](D3D12CommandList& list)
			{
				if (sceneData.SkyEnviroment.Color)
				{
					GraphicsCommands::Blit(list, *sceneData.SkyEnviroment.Color, *probeMap.Color, face, face);
				}

				list.StartRasterPass("Reflection Probe");
				list.SetRenderTargets({ .ColorTargets = { probeMap.Color.get() }, .DepthStencilTarget = probeMap.Depth.get(),
					.ColorSlice = face, .DepthStencilSlice = face });
				list.ClearRenderTargets({ .ColorTarget = sceneData.SkyEnviroment.Color ? nullptr : probeMap.Color.get(),
					.DepthStencilTarget = probeMap.Depth.get(), .ClearColor = sceneData.SkyEnviroment.SkyColor, .Slice = face });
				list.SetViewport(RenderViewport::FromTexture(*probeMap.Color));

				GraphicsPSOInfo pso;
				pso.DepthStencil.EnableDepth = true;
				pso.Rasterizer.CullMode = D3D12_CULL_MODE_BACK;
				auto* shader = D3D12Device::GetOrCreateCombinedShader("ReflectionProbe_vs_ps.hlsl", {});
				pso.VertexShader = shader->GetVertexShader();
				pso.PixelShader = shader->GetPixelShader();
				list.SetGraphicsPSO(pso);

				const auto& shadows = probeMap.Shadows.GetBuffer(sceneData.FrameIndex);
				for (const RenderProxy& renderObject : culled.Data)
				{
					list.SetIndexBuffer(*renderObject.MeshAsset->GPUIndices);
					ShaderVariableBuilder(list)
						.Add(sceneData.GetSceneDataBuffer().GetCBV())
						.Add(shadows.GetSRV())
						.Add(probeIndex)
						.Add(face)
						.Add(renderObject.ModelDataArrayIndex)
						.Add(renderObject.ModelDataArrayIndex)
						.Add(sceneData.GetMaterialLibrary().GetMaterialIndex(renderObject.SubMesh.Material.GetID()))
						.Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearClamp()))
						.Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearBorder()))
						.Add(D3D12Device::GetOrCreateSampler(SamplerComparisonDesc::LinearMipPointBorder(D3D12_COMPARISON_FUNC_LESS_EQUAL)))
						.Add(sceneData.SkyEnviroment.Irradiance ? sceneData.SkyEnviroment.Irradiance->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex() : -1)
						.Add(sceneData.SkyEnviroment.Prefilter ? sceneData.SkyEnviroment.Prefilter->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex() : -1)
						.Add(SharedRenderResources::Get().GetBRDFLUT().GetSRV(SRVTextureViewInfo::Texture2D()))
						.Submit();

					list.DrawIndexedInstanced(renderObject.SubMesh.IndexCount, 1, renderObject.SubMesh.IndexOffset, 0, 0);
				}
				list.EndRasterPass();

				if (face == CUBEMAP_SLICES - 1)
				{
					GraphicsCommands::GenerateIrradiance(list, *probeMap.Color, *probeMap.Irradiance, probeMap.Irradiance->GetWidth());
					GraphicsCommands::GeneratePrefilter(list, *probeMap.Color, *probeMap.Prefilter);
				}
			});
	}


	void DebugLinesPass::AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData)
	{
		builder.AddPass("DebugRenderer", [&viewData, &sceneData](D3D12CommandList &list)
			{
				list.StartRasterPass("DebugRenderer Pass");

				list.SetRenderTargets({ .ColorTargets = { viewData.ColorTarget.get() }, .DepthStencilTarget = viewData.DepthTarget.get() });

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
					.Add(viewData.GetViewDataBuffer().GetCBV())
					.Add(sceneData.GetDebugLineBuffer().GetSRV())
					.Submit();

				list.DrawInstanced(sceneData.GetDebugLineBuffer().GetNumWritten(), 1, 0, 0);

				list.EndRasterPass();
			});
	}
}
