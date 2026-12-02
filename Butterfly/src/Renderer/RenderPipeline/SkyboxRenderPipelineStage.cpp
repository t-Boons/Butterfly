#pragma once
#include "Renderer/RenderPipeline/SkyboxRenderPipelineStage.hpp"
#include "Renderer/Renderer.hpp"
#include "Renderer/D3D12/D3D12Sampler.hpp"
#include "Renderer/D3D12/D3D12CommandQueue.hpp"
#include "Renderer/D3D12/D3D12CommandList.hpp"

#include "Renderer/Scene.hpp"
#include "Renderer/View.hpp"

#include "Core/Application.hpp"
#include "Renderer/Renderer.hpp"
#include "Renderer/StagingBuffer.hpp"

namespace Butterfly
{
	void SkyboxPreperationPass::AddPass(SceneData &sceneData, D3D12CommandList &list)
	{
		if (sceneData.IsEnviromentDirty && sceneData.EnviromentSource.Type != EnviromentObject::Source::None)
		{
			uint32_t width = 0, height = 0;
			DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;

			if (sceneData.EnviromentSource.Type == EnviromentObject::Source::Cubemap)
			{
				std::array<Texture*, 6> textures{};
				for (uint32_t i = 0; i < 6; ++i)
				{
					TextureAsset* asset = Application::Get().GetAssetManager().Resolve<TextureAsset>(sceneData.EnviromentSource.Faces[i]);
					if (asset)
					{
						if (asset->Texture)
						{
							textures[i] = asset->Texture.get();
							width = asset->Texture->Width();
							height = asset->Texture->Height();
							format = asset->Texture->Format();
						}
					}
				}

				if (std::all_of(textures.begin(), textures.end(), [](const Texture *tex)
								{ return !tex; }))
				{
					BF_CORE_LOG_WARN("No valid textures found for skybox cubemap. Skipping load & Unloading.");
					sceneData.Enviroment = {};
					return;
				};

				TextureDesc desc;
				desc.Width = width;
				desc.Height = height;
				desc.ArraySize = 6;
				desc.NumMips = 6;
				desc.Format = format;
				desc.ViewTypes = TextureDesc::ViewType::ShaderResource;
				desc.Dimension = TextureDimension::Texture2D;
				desc.DebugName = "SkyboxCubemap";

				sceneData.Enviroment.Sky = MakeRef<Texture>(desc);

				for (uint32_t i = 0; i < 6; ++i)
				{
					if(!textures[i])
					{
						continue;
					}
					GraphicsCommands::CopyTexture(list, *textures[i], *sceneData.Enviroment.Sky, 0, i);
				}
			}

			if(sceneData.EnviromentSource.Type == EnviromentObject::Source::HDRI)
			{
				TextureAsset *asset = Application::Get().GetAssetManager().Resolve<TextureAsset>(sceneData.EnviromentSource.HDRI);
				if (!asset || !asset->Texture)
				{
					return;
				}

				const uint32_t cubemapSize = asset->Texture->Height();
				TextureDesc desc;
				desc.Width = cubemapSize;
				desc.Height = cubemapSize;
				desc.ArraySize = 6;
				desc.NumMips = 6;
				desc.Format = asset->Texture->Format();
				desc.ViewTypes = TextureDesc::ViewType::ShaderResource | TextureDesc::ViewType::UnorderedAccess;
				desc.DebugName = "SkyboxCubemap";
				sceneData.Enviroment.Sky = MakeRef<Texture>(desc);

				format = asset->Texture->Format();

				GraphicsCommands::EquirectangularToCubemap(list, *asset->Texture, *sceneData.Enviroment.Sky);
			}

			if (format != DXGI_FORMAT_UNKNOWN)
			{
				for (uint32_t i = 0; i < 6; ++i)
				{
					GraphicsCommands::GenerateMips(list, *sceneData.Enviroment.Sky, i);
				}

				TextureDesc irradianceDesc;
				irradianceDesc.Format = format;
				irradianceDesc.Dimension = TextureDimension::Texture2D;
				irradianceDesc.Width = 32;
				irradianceDesc.Height = 32;
				irradianceDesc.ArraySize = 6;
				irradianceDesc.NumMips = 1;
				irradianceDesc.ViewTypes = TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
				irradianceDesc.DebugName = "SkyboxIrradiance";
				sceneData.Enviroment.Irradiance = MakeRef<Texture>(irradianceDesc);

				GraphicsCommands::GenerateIrradiance(list, *sceneData.Enviroment.Sky, *sceneData.Enviroment.Irradiance, 32);

				TextureDesc prefilterDesc;
				prefilterDesc.Format = format;
				prefilterDesc.Dimension = TextureDimension::Texture2D;
				prefilterDesc.Width = 256;
				prefilterDesc.Height = 256;
				prefilterDesc.ArraySize = 6;
				prefilterDesc.NumMips = 6;
				prefilterDesc.ViewTypes = TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
				prefilterDesc.DebugName = "SkyboxPrefilter";
				sceneData.Enviroment.Prefilter = MakeRef<Texture>(prefilterDesc);

				GraphicsCommands::GeneratePrefilter(list, *sceneData.Enviroment.Sky, *sceneData.Enviroment.Prefilter);
			}
		}
	}

	void SkyboxRenderPipelineStage::AddPass(GraphBuilder& builder,const SceneData& sceneData, const ViewData& viewData)
	{
		if (!sceneData.Enviroment.Sky.get())
		{
			return;
		}

		SkyboxPassParams* params = builder.AllocParameters<SkyboxPassParams>();
		params->SkyboxTexture = sceneData.Enviroment.Sky.get();
		params->IrradianceTexture = sceneData.Enviroment.Irradiance.get();
		params->PrefilterTexture = sceneData.Enviroment.Prefilter.get();

		builder.AddPass<SkyboxPassParams>("Skybox",
			[&viewData, &sceneData](const SkyboxPassParams& params, D3D12CommandList& list)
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
				pso.PixelShader = ShaderCache::GetOrCreate("Skybox_frag.hlsl");
				pso.VertexShader = ShaderCache::GetOrCreate("Fullscreen_vert.hlsl");
				list.SetGraphicsPSO(pso);

				D3D12Sampler& sampler = SamplerCache::GetOrCreate(SamplerDesc::LinearWrap().MinMaxMip(0.0f, 0.0f));

				ShaderVariableBuilder(list)
					.Add(viewData.GetCameraDataBuffer()->CBV())
					.Add(sampler)
					.Add(sceneData.Enviroment.Sky->SRV(SRVTextureViewInfo::Cubemap()))
					.Submit();

				list.DrawInstanced(6, 1, 0, 0);

				list.EndRenderPass();
			});
	}
}
