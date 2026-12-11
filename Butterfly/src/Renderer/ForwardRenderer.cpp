#include "Renderer/ForwardRenderer.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/DebugRenderer.hpp"
#include "Renderer/Renderer.hpp"
#include "Renderer/View.hpp"
#include "Renderer/Scene.hpp"
#include "Renderer/Graph/GraphBuilder.hpp"
#include "Renderer/RenderPipeline.hpp"
#include "Renderer/GPUStructs.hpp"

#include <bit>

namespace Butterfly
{	
	inline void ClearViewportTargets(GraphBuilder& builder, Texture& renderTarget, Texture& depthTarget, const glm::vec4& clearColor)
	{
		builder.AddPass("ClearRenderTargetPass", [clearColor, &renderTarget, &depthTarget](D3D12CommandList& commandList)
		{
			commandList.StartRasterPass("Clear Render Target: " + renderTarget.GetDebugName());
			commandList.ClearRenderTargets({ .ColorTarget = &renderTarget, .DepthStencilTarget = &depthTarget, .ClearColor = clearColor });
			commandList.EndRasterPass();
		});
	}

	inline void RenderViewport(GraphBuilder& builder, const IViewportClient& viewClient, const SceneData& sceneData, ViewData& viewData)
	{
		const RenderSettings renderSettings = viewClient.GetSettings();

		if(!renderSettings.ShouldBeRendered)
		{
			ClearViewportTargets(builder, *viewData.ColorTarget, *viewData.DepthTarget, sceneData.SkyEnviroment.SkyColor);
			return;
		}

		ClearViewportTargets(builder, *viewData.ColorTarget, *viewData.DepthTarget, sceneData.SkyEnviroment.SkyColor);

		ShadowRenderPipelineStage::AddPass(builder, sceneData, viewData);
		SkyboxPass::AddPass(builder, sceneData, viewData);
		ForwardRenderPass::AddPass(builder, sceneData, viewData);

		if (renderSettings.DrawDebugLines) DebugLinesPass::AddPass(builder, sceneData, viewData);
	}

	inline void WriteSceneDataToGPU(SceneData& sceneData, uint32_t frameIndex)
	{
		sceneData.Frames.Get(frameIndex).LightDataBuffer->Clear();
		sceneData.Frames.Get(frameIndex).ReflectionProbeBuffer->Clear();
		sceneData.Frames.Get(frameIndex).DebugLineBuffer->Clear();

		for (const auto& light : sceneData.Lights)
		{
			GPUStructs::Light lightData;
			lightData.Type = static_cast<uint32_t>(light.Type);
			lightData.Color = light.Color;
			lightData.Position = light.Position;
			lightData.Direction = light.Direction;
			lightData.Range = light.Range;
			lightData.InnerConeAngleCos = light.InnerConeAngleCos;
			lightData.OuterConeAngleCos = light.OuterConeAngleCos;
			sceneData.Frames.Get(frameIndex).LightDataBuffer->Data.push_back(lightData);
		}

		for(const auto& reflectionProbe : sceneData.ReflectionProbes)
		{
			GPUStructs::ReflectionProbe reflectionProbeData;
			const glm::mat4 projection = Utils::GetCubemapProjectionMatrix();

			std::array<glm::mat4, 6> viewMatrices;
			Utils::GetCubemapViewMatrices(reflectionProbe.Position, viewMatrices);

			for (int i = 0; i < 6; i++)
			{
				reflectionProbeData.ViewProjection[i] = projection * viewMatrices[i];
			}

			reflectionProbeData.Min = reflectionProbe.WorldBounds.Min;
			reflectionProbeData.Max = reflectionProbe.WorldBounds.Max;
			reflectionProbeData.Position = reflectionProbe.Position;
		
			const UUID& id = reflectionProbe.ReflectionProbeEntityID;

			auto it = sceneData.ReflectionProbeMapCache.find(id);
			if(it == sceneData.ReflectionProbeMapCache.end())
			{
				SceneData::ReflectionProbeMap newMap;

				TextureDesc desc;
				desc.ArraySize = 6;
				desc.Width = reflectionProbe.Resolution;
				desc.Height = reflectionProbe.Resolution;
				desc.NumMips = 1;
				desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
				desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
				desc.DebugName = "ReflectionProbeColor";
			
				newMap.Color = D3D12Device::CreateTexture(desc);

				desc.Format = DXGI_FORMAT_D32_FLOAT;
				desc.ViewTypes = TextureDesc::DepthStencilable | TextureDesc::ShaderResource;
				desc.DebugName = "ReflectionProbeDepth";
				newMap.Depth = D3D12Device::CreateTexture(desc);


				desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
				desc.Width = 32;
				desc.Height = 32;
				desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
				desc.DebugName = "ReflectionProbeIrradiance";
				newMap.Irradiance = D3D12Device::CreateTexture(desc);

				desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
				desc.Width = reflectionProbe.Resolution;
				desc.Height = reflectionProbe.Resolution;
				desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
				desc.DebugName = "ReflectionProbePrefilter";
				desc.NumMips = 6;
				newMap.Prefilter = D3D12Device::CreateTexture(desc);

				newMap.CurrentFrame = frameIndex;

				sceneData.ReflectionProbeMapCache.emplace(id, std::move(newMap));
				it = sceneData.ReflectionProbeMapCache.find(id);
			}

			it->second.CurrentFrame = frameIndex;
			reflectionProbeData.ColorTextureIndex = it->second.Color->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex();
			reflectionProbeData.IrradianceTextureIndex = it->second.Irradiance->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex();
			reflectionProbeData.PrefilterTextureIndex = it->second.Prefilter->GetSRV(SRVTextureViewInfo::Cubemap()).GetViewIndex();

			sceneData.Frames.Get(frameIndex).ReflectionProbeBuffer->Data.push_back(reflectionProbeData);
		}

		std::erase_if(sceneData.ReflectionProbeMapCache, [frameIndex](const auto& pair) { return pair.second.CurrentFrame != frameIndex; });

		for(const auto& debugLine : Application::Get().GetRenderer().GetDebugRenderer().GetDebugDrawVertices())
		{
			GPUStructs::DebugLine debugLineData;
			debugLineData.Position = debugLine.Position;
			debugLineData.Color = debugLine.Color;
			sceneData.Frames.Get(frameIndex).DebugLineBuffer->Data.push_back(debugLineData);
		}


		auto &SceneDataBuffer = sceneData.Frames.Get(frameIndex).SceneDataBuffer;

		SceneDataBuffer->Data.MeshBuffer = sceneData.RenderObjectCuller.GetMeshDataBufferView(frameIndex);
		SceneDataBuffer->Data.NumMeshes = sceneData.RenderObjectCuller.GetMeshDataBufferNum(frameIndex);

		SceneDataBuffer->Data.ModelBuffer = sceneData.RenderObjectCuller.GetModelDataBufferView(frameIndex);
		SceneDataBuffer->Data.NumModels = sceneData.RenderObjectCuller.GetModelDataBufferNum(frameIndex);

		SceneDataBuffer->Data.LightBuffer = sceneData.Frames.Get(frameIndex).LightDataBuffer->GetSRV().GetViewIndex();
		SceneDataBuffer->Data.NumLights = static_cast<int>(sceneData.Frames.Get(frameIndex).LightDataBuffer->Data.size());

		SceneDataBuffer->Data.MaterialBuffer = sceneData.Frames.Get(frameIndex).Materials->GetMaterialBuffer().GetSRV().GetViewIndex();
		SceneDataBuffer->Data.NumMaterials = static_cast<int>(sceneData.Frames.Get(frameIndex).Materials->GetNumMaterials());

		SceneDataBuffer->Data.ReflectionProbeBuffer = sceneData.Frames.Get(frameIndex).ReflectionProbeBuffer->GetSRV().GetViewIndex();
		SceneDataBuffer->Data.NumReflectionProbes = static_cast<int>(sceneData.Frames.Get(frameIndex).ReflectionProbeBuffer->Data.size());

		sceneData.Frames.Get(frameIndex).LightDataBuffer->Write();
		sceneData.Frames.Get(frameIndex).ReflectionProbeBuffer->Write();
		sceneData.Frames.Get(frameIndex).DebugLineBuffer->Write();
		sceneData.Frames.Get(frameIndex).SceneDataBuffer->Write();
	}

	inline void UpdateScene(const IScene* scene, SceneData& data, uint32_t frameIndex, GraphBuilder& builder)
	{
		data.FrameIndex = frameIndex;
		data.Lights.clear();
		data.ReflectionProbes.clear();
		SceneBuilder sceneBuilder(data);

		data.RenderObjectCuller.Start(frameIndex);
		scene->Gather(sceneBuilder);
		data.RenderObjectCuller.Write();

		data.Frames.Get(frameIndex).Materials->Validate();
		
		
		WriteSceneDataToGPU(data, frameIndex);

		Application::Get().GetRenderer().GetDebugRenderer().ClearDebugDrawVertices();
		
		SkyboxPreperationPass::AddPass(data, builder);
	}

	void UpdateViewport(IViewportClient* client, ViewData& data, SceneData& sceneData, uint32_t frameIndex, uint64_t fenceValue, GraphBuilder& builder)
	{
		BF_PROFILE_EVENT();

		glm::ivec2 viewportSize = client->GetViewportSize();
		viewportSize = glm::max(viewportSize, glm::ivec2(1, 1));

		if(!data.ColorTarget || data.ColorTarget->GetWidth() != viewportSize.x || data.ColorTarget->GetHeight() != viewportSize.y)
		{
			data.ColorTarget.reset();
			data.DepthTarget.reset();

			TextureDesc desc;
			desc.Width = viewportSize.x;
			desc.Height = viewportSize.y;
			desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
			desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
			data.ColorTarget = D3D12Device::CreateTexture(desc);

			desc.Format = DXGI_FORMAT_D32_FLOAT;
			desc.ViewTypes = TextureDesc::DepthStencilable | TextureDesc::ShaderResource;
			data.DepthTarget = D3D12Device::CreateTexture(desc);

			client->OnResize(viewportSize);
		}

		data.FrameIndex = frameIndex;
		data.FenceValue = fenceValue;
		data.Size = viewportSize;

		CameraData cameraData = client->GetCamera();

		auto& viewDataBuffer = data.Frames.Get(frameIndex).ViewDataBuffer->Data;
		viewDataBuffer.Camera.ViewProjection = cameraData.ViewProjection;
		viewDataBuffer.Camera.InverseProjection = cameraData.InverseProjection;
		viewDataBuffer.Camera.InverseView = cameraData.InverseView;
		viewDataBuffer.Camera.CameraPosition = cameraData.CameraPosition;
		viewDataBuffer.Camera.Near = cameraData.Near;
		viewDataBuffer.Camera.Far = cameraData.Far;

		{
			data.ShadowMaps.Start(frameIndex);
			
			ShadowMapCreateInfo info;
			info.CamViewProjection = cameraData.ViewProjection;
			info.CamNear = cameraData.Near;
			info.CamFar = cameraData.Far;

			for (uint32_t i = 0; i < sceneData.Lights.size(); ++i)
			{
				info.Type = sceneData.Lights[i].Type;
				info.LightDirection = sceneData.Lights[i].Direction;
				info.LightPosition = sceneData.Lights[i].Position;
				info.Resolution = sceneData.Lights[i].ShadowResolution;
				info.NumCascades = sceneData.Lights[i].NumCascades;
				info.CascadeSplits = sceneData.Lights[i].CascadeSplits;
				info.Range = sceneData.Lights[i].Range;
				info.InnerConeAngleCos = sceneData.Lights[i].InnerConeAngleCos;
				info.OuterConeAngleCos = sceneData.Lights[i].OuterConeAngleCos;

				sceneData.Frames.Get(frameIndex).LightDataBuffer->Data[i].ShadowMapIndex = data.ShadowMaps.CreateShadowMap(sceneData.Lights[i].LightEntityID, info, sceneData.RenderObjectCuller);
			}

			sceneData.Frames.Get(frameIndex).LightDataBuffer->Write();
			data.ShadowMaps.End();

		}

		sceneData.RenderObjectCuller.SetCullingFrustum(cameraData.ViewProjection);
		sceneData.RenderObjectCuller.FetchCulledRenderProxies(data.CulledRenderProxies);

		viewDataBuffer.NumShadowMaps = data.ShadowMaps.GetNumShadowMaps(frameIndex);
		viewDataBuffer.ShadowMapBuffer = data.ShadowMaps.GetSRVIndex(frameIndex);
		data.Frames.Get(frameIndex).ViewDataBuffer->Write();
	}

	void RenderScene(GraphBuilder& builder, SceneData& data)
	{
		for(uint32_t probe = 0; probe < data.ReflectionProbes.size(); ++probe)
		{
			for(uint32_t face = 0; face < 6; ++face)
			{
				ReflectionProbePass::AddPass(builder, data, probe, face);
			}
		}
	}

	ForwardRenderer::ForwardRenderer()
	{
		BF_CORE_LOG_INFO("Initializing ForwardRenderer");
	}

	void ForwardRenderer::RegisterRendererExtention(IRendererExtention* extention)
	{
		if (std::find(m_rendererExtentions.begin(), m_rendererExtentions.end(), extention) == m_rendererExtentions.end())
		{
			m_rendererExtentions.push_back(extention);
		}
	}

	void ForwardRenderer::UnRegisterRendererExtention(IRendererExtention* extention)
	{
		m_rendererExtentions.erase(std::remove(m_rendererExtentions.begin(), m_rendererExtentions.end(), extention), m_rendererExtentions.end());
	}

	void ForwardRenderer::RegisterScene(const IScene* scene)
	{
		if (m_sceneData.find(scene) == m_sceneData.end())
		{
			m_sceneData[scene] = MakeScope<SceneData>();
		}
	}

	void ForwardRenderer::UnRegisterScene(const IScene* scene)
	{
		m_sceneData.erase(scene);
	}

	void ForwardRenderer::RegisterViewport(IViewportClient *client)
	{
		if (m_viewData.find(client) == m_viewData.end())
		{
			m_viewData[client] = MakeScope<ViewData>();
		}
	}

	void ForwardRenderer::UnRegisterViewport(IViewportClient *client)
	{
		m_viewData.erase(client);
	}

	ViewData *ForwardRenderer::GetViewportDateTemporary(IViewportClient *client)
	{
		if (m_viewData.find(client) != m_viewData.end())
		{
			return m_viewData[client].get();
		}
		return nullptr;
	}

	void ForwardRenderer::Render(GraphBuilder& builder, uint32_t frameIndex, uint64_t fenceValue)
	{
		// Update all scenes and viewports for the current frame.
		for (auto &[scene, data] : m_sceneData)
		{
			UpdateScene(scene, *data, frameIndex, builder);
		}

		for (auto &[scene, data] : m_sceneData)
		{
			for (auto &[viewClient, viewData] : m_viewData)
			{
				if(scene == viewClient->GetScene())
				{
					UpdateViewport(viewClient, *viewData, *data, frameIndex, fenceValue, builder);
				}
			}
		}

		// Call OnPreRender for all registered renderer extentions for each viewport.
		for (auto &[client, data] : m_viewData)
		{
			for(auto& extention : m_rendererExtentions)
			{
				ViewRenderContext context{*client, *m_sceneData[client->GetScene()], *data};
				extention->OnPreRender(context);
			}
		}

		for (auto &[scene, data] : m_sceneData)
		{
			builder.BeginGPUMarker("Render Scene: " + scene->GetName());
			RenderScene(builder, *data);
			builder.EndGPUMarker();

			for (auto &[viewClient, viewData] : m_viewData)
			{
				if (viewClient->GetScene() != scene)
				{
					continue;
				}

				builder.BeginGPUMarker("View: " + viewClient->GetName());

				SceneData &sceneData = *m_sceneData[viewClient->GetScene()];
				RenderViewport(builder, *viewClient, sceneData, *viewData);

				for (auto &extention : m_rendererExtentions)
				{
					ViewRenderContext context{*viewClient, sceneData, *viewData};
					extention->OnRender(builder, context);
				}

				builder.AddPass("Prepare View Color for Sampling", [colorTarget = viewData->ColorTarget.get()](D3D12CommandList& list)
				{
					colorTarget->GetResource().TransitionAll(list, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
				});

				builder.EndGPUMarker();
			}
		}
	}

	ForwardRenderer::~ForwardRenderer()
	{
		BF_CORE_LOG_INFO("Shutting down ForwardRenderer");

		m_sceneData.clear();
		m_viewData.clear();
		
		m_rendererExtentions.clear();
		m_viewData.clear();
		m_sceneData.clear();
	}
}
