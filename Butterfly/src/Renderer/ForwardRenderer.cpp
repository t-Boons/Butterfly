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
	inline void ClearColorTarget(GraphBuilder& builder, Texture& renderTarget, Texture& depthTarget, const glm::vec4& clearColor)
	{
		builder.AddPass("ClearRenderTargetPass", [clearColor, &renderTarget, &depthTarget](D3D12CommandList& commandList)
		{
			commandList.StartRasterPass("Clear Render Target: " + renderTarget.GetDebugName());
			commandList.ClearColorTarget(renderTarget, clearColor);
			commandList.ClearDepthStencilTarget(depthTarget, 1.0f, 0);
			commandList.EndRasterPass();
		});
	}

	inline void RenderViewport(GraphBuilder& builder, const SceneData& sceneData, ViewData& viewData,
		const RenderSettings& renderSettings)
	{
		if(!renderSettings.ShouldBeRendered)
		{
			ClearColorTarget(builder, *viewData.ColorTarget, *viewData.DepthTarget, sceneData.SkyEnviroment.SkyColor);
			return;
		}

		ClearColorTarget(builder, *viewData.ColorTarget, *viewData.DepthTarget, sceneData.SkyEnviroment.SkyColor);
		SkyboxPass::AddPass(builder, sceneData, viewData);
		ForwardRenderPass::AddPass(builder, sceneData, viewData);
		if (renderSettings.DrawDebugLines) DebugLinesPass::AddPass(builder, sceneData, viewData);
	}

	inline void WriteSceneDataToGPU(SceneData& sceneData, uint32_t frameIndex)
	{
		sceneData.Frames.Get(frameIndex).LightDataBuffer->Clear();
		sceneData.Frames.Get(frameIndex).ModelDataBuffer->Clear();
		sceneData.Frames.Get(frameIndex).MeshDataBuffer->Clear();
		sceneData.Frames.Get(frameIndex).ReflectionProbeBuffer->Clear();
		sceneData.Frames.Get(frameIndex).DebugLineBuffer->Clear();

		for(const auto& object : sceneData.Objects)
		{
			GPUStructs::Mesh meshData;
			meshData.PositionBuffer = object.Mesh->GPUPositions->GetSRV().GetViewIndex();
			meshData.NormalBuffer = object.Mesh->GPUNormals ? object.Mesh->GPUNormals->GetSRV().GetViewIndex() : -1;
			meshData.TangentBuffer = object.Mesh->GPUTangents ? object.Mesh->GPUTangents->GetSRV().GetViewIndex() : -1;
			meshData.UVBuffer = object.Mesh->GPUUVs ? object.Mesh->GPUUVs->GetSRV().GetViewIndex() : -1;
			sceneData.Frames.Get(frameIndex).MeshDataBuffer->Data.push_back(meshData);

			GPUStructs::Model model;
			model.ModelMatrix = object.Transform;
			model.InverseModelMatrix = glm::inverse(model.ModelMatrix);
			model.NormalMatrix = glm::transpose(glm::inverse(model.ModelMatrix));
			if (object.Mesh->GetSDF())
			{
				model.SDFResolution = glm::vec4(object.Mesh->GetSDF()->GetSDFResolution(), 0.0f);
				model.SDFTextureIndex = object.Mesh->GetSDF()->GetSDFTexture()->GetSRV(SRVTextureViewInfo::Texture2D()).GetViewIndex();
				model.SDFBoundsMin = glm::vec4(object.Mesh->GetSDF()->GetSDFBounds().Min, 0.0f);
				model.SDFBoundsSize = glm::vec4(object.Mesh->GetSDF()->GetSDFBounds().GetSize(), 0.0f);
			}
			else
			{
				model.SDFTextureIndex = -1;
			}

			sceneData.Frames.Get(frameIndex).ModelDataBuffer->Data.push_back(model);
		}

		for (const auto& light : sceneData.Lights)
		{
			GPUStructs::Light lightData;
			lightData.Type = light.Type;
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

		sceneData.Frames.Get(frameIndex).LightDataBuffer->Write();
		sceneData.Frames.Get(frameIndex).MeshDataBuffer->Write();
		sceneData.Frames.Get(frameIndex).ModelDataBuffer->Write();
		sceneData.Frames.Get(frameIndex).ReflectionProbeBuffer->Write();
		sceneData.Frames.Get(frameIndex).DebugLineBuffer->Write();
	}

	inline void UpdateScene(const IScene* scene, SceneData& data, uint32_t frameIndex, GraphBuilder& builder)
	{
		data.FrameIndex = frameIndex;
		data.Objects.clear();
		data.Lights.clear();
		data.ReflectionProbes.clear();
		SceneBuilder sceneBuilder(data);
		scene->Gather(sceneBuilder);

		data.Frames.Get(frameIndex).Materials->Validate();
		
		
		WriteSceneDataToGPU(data, frameIndex);

		Application::Get().GetRenderer().GetDebugRenderer().ClearDebugDrawVertices();
		
		SkyboxPreperationPass::AddPass(data, builder);
	}

	void UpdateViewport(IViewportClient* client, ViewData& data, const SceneData& sceneData, uint32_t frameIndex, uint64_t fenceValue, GraphBuilder& builder)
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

		data.Frames.Get(frameIndex).CameraDataBuffer->Data.ViewProjection = cameraData.ViewProjection;
		data.Frames.Get(frameIndex).CameraDataBuffer->Data.InverseProjection = cameraData.InverseProjection;
		data.Frames.Get(frameIndex).CameraDataBuffer->Data.InverseView = cameraData.InverseView;
		data.Frames.Get(frameIndex).CameraDataBuffer->Data.CameraPosition = cameraData.CameraPosition;
		data.Frames.Get(frameIndex).CameraDataBuffer->Data.Near = cameraData.Near;
		data.Frames.Get(frameIndex).CameraDataBuffer->Data.Far = cameraData.Far;
		data.Frames.Get(frameIndex).CameraDataBuffer->Write();

		data.ShadowMaps.Update(cameraData, sceneData);

		const uint32_t numLights = sceneData.Lights.size();
		const auto &shadowMaps = data.ShadowMaps.GetShadowMaps();

		Frustum cameraFrustum = Frustum{cameraData.ViewProjection, {}};
		cameraFrustum.UpdatePlanes();

		data.CulledRenderObjects.clear();
		data.MeshesInLevel = 0;

		// Clear shadow render lists once.
		for (int i = 0; i < numLights; ++i)
		{
			for (int j = 0; j < shadowMaps[i].NumSlices; ++j)
			{
				data.ShadowRenderObjects[i][j].clear();
				data.ShadowLightFrustums[i][j].Projection = shadowMaps[i].LightViewProjections[j];
				data.ShadowLightFrustums[i][j].UpdatePlanes();
			}
		}

		for (int x = 0; x < sceneData.Objects.size(); ++x)
		{
			const auto &mesh = sceneData.Objects[x];
			for (const auto &subm : mesh.Mesh->GetSubMeshes())
			{
				data.MeshesInLevel++;

				AABB worldAABB = subm.SubBounds.Transform(mesh.Transform);

				// Camera culling
				if (worldAABB.IntersectsFrustum(cameraFrustum))
				{
					data.CulledRenderObjects.push_back({mesh.Mesh, subm, mesh.Entity, x});
				}

				// Shadow culling
				for (uint32_t i = 0; i < numLights; ++i)
				{
					for (int j = 0; j < shadowMaps[i].NumSlices; ++j)
					{
						if (worldAABB.IntersectsFrustum(data.ShadowLightFrustums[i][j]))
						{
							data.ShadowRenderObjects[i][j].push_back({mesh.Mesh, subm, mesh.Entity, x});
						}
					}
				}
			}
		}

		auto &FrameDataBuffer = data.Frames.Get(frameIndex).FrameDataBuffer;

		FrameDataBuffer->Data.MeshBuffer = sceneData.Frames.Get(frameIndex).MeshDataBuffer->GetSRV().GetViewIndex();
		FrameDataBuffer->Data.NumMeshes = static_cast<int>(sceneData.Frames.Get(frameIndex).MeshDataBuffer->Data.size());

		FrameDataBuffer->Data.ModelBuffer = sceneData.Frames.Get(frameIndex).ModelDataBuffer->GetSRV().GetViewIndex();
		FrameDataBuffer->Data.NumModels = static_cast<int>(sceneData.Frames.Get(frameIndex).ModelDataBuffer->Data.size());

		FrameDataBuffer->Data.LightBuffer = sceneData.Frames.Get(frameIndex).LightDataBuffer->GetSRV().GetViewIndex();
		FrameDataBuffer->Data.NumLights = static_cast<int>(sceneData.Frames.Get(frameIndex).LightDataBuffer->Data.size());

		FrameDataBuffer->Data.ShadowMapBuffer = data.ShadowMaps.GetSRV().GetViewIndex();
		FrameDataBuffer->Data.NumShadowMaps = static_cast<int>(data.ShadowMaps.GetNumShadowMaps());

		FrameDataBuffer->Data.MaterialBuffer = sceneData.Frames.Get(frameIndex).Materials->GetMaterialBuffer().GetSRV().GetViewIndex();
		FrameDataBuffer->Data.NumMaterials = static_cast<int>(sceneData.Frames.Get(frameIndex).Materials->GetNumMaterials());
		
		FrameDataBuffer->Data.ReflectionProbeBuffer = sceneData.Frames.Get(frameIndex).ReflectionProbeBuffer->GetSRV().GetViewIndex();
		FrameDataBuffer->Data.NumReflectionProbes = static_cast<int>(sceneData.Frames.Get(frameIndex).ReflectionProbeBuffer->Data.size());

		FrameDataBuffer->Data.CameraConstantData = data.Frames.Get(frameIndex).CameraDataBuffer->GetCBV().GetViewIndex();

		FrameDataBuffer->Write();
	};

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
			const auto view = std::find_if(m_viewData.begin(), m_viewData.end(), [scene](const auto& entry)
			{
				return entry.first->GetScene() == scene;
			});
			if (view == m_viewData.end())
			{
				continue;
			}

			builder.BeginGPUMarker("Render Scene: " + scene->GetName());

			const bool captureReflectionProbe = !data->ReflectionProbeMapCache.empty();
			for (auto &[viewClient, viewData] : m_viewData)
			{
				if (viewClient->GetScene() != scene)
				{
					continue;
				}

				const bool suppliesProbeShadows = captureReflectionProbe && viewClient == view->first;
				if (viewClient->GetSettings().ShouldBeRendered || suppliesProbeShadows)
				{
					builder.BeginGPUMarker("Shadows: " + viewClient->GetName());
					ShadowRenderPipelineStage::AddPass(builder, *data, *viewData);
					builder.EndGPUMarker();
				}
			}

			ReflectionProbePass::AddPass(builder, *data, view->second->GetFrameDataBuffer().GetCBV());
			
			builder.EndGPUMarker();
		}

		// Record all commands to render all viewports.
		for (auto &[client, data] : m_viewData)
		{
			builder.BeginGPUMarker("View " + client->GetName());

			SceneData &sceneData = *m_sceneData[client->GetScene()];
			const RenderSettings renderSettings = client->GetSettings();
			RenderViewport(builder, sceneData, *data, renderSettings);

			for(auto& extention : m_rendererExtentions)
			{
				ViewRenderContext context{*client, sceneData, *data};
				extention->OnRender(builder, context);
			}

			builder.AddPass("Prepare View Color for Sampling", [colorTarget = data->ColorTarget.get()](D3D12CommandList& list)
			{
				colorTarget->GetResource().TransitionAll(list, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
			});
			builder.EndGPUMarker();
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
