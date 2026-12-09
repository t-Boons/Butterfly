#pragma once
#include "Renderer/RenderPipeline/SkyboxPass.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/Graph/GraphBuilder.hpp"

#include "Renderer/Scene.hpp"
#include "Renderer/View.hpp"


namespace Butterfly
{
	void SkyboxPreperationPass::AddPass(SceneData& sceneData, GraphBuilder &builder)
	{
		if(!sceneData.IsEnviromentDirty)
		{
			return;
		}

		if(sceneData.EnviromentSource.Type == EnviromentObject::Source::None)
		{
			sceneData.SkyEnviroment = {};
		}
		else
		{
			if (sceneData.EnviromentSource.Type == EnviromentObject::Source::Cubemap)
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

			if (sceneData.EnviromentSource.Type == EnviromentObject::Source::HDRI)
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

		builder.AddPass("Skybox",
			[&viewData, &sceneData](D3D12CommandList& list)
			{
				BF_PROFILE_EVENT_DYNAMIC("Skybox pass");

				RasterPassStartInfo info;
				info.RenderTarget = viewData.ColorTarget.get();
				info.DepthStencil = viewData.DepthTarget.get();
				info.RenderTargetLoadOp = LoadOP::Load;
				info.DepthStencilLoadOp = LoadOP::Load;
				list.StartRenderPass(info, "Skybox Pass");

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
					.Add(viewData.GetCameraDataBuffer().GetCBV())
					.Add(D3D12Device::GetOrCreateSampler(SamplerDesc::LinearWrap().MinMaxMip(0.0f, 0.0f)))
					.Add(sceneData.SkyEnviroment.Color->GetSRV(SRVTextureViewInfo::Cubemap()))
					.Submit();

				list.DrawInstanced(6, 1, 0, 0);

				list.EndRenderPass();
			});
	}
}
