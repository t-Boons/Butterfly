#include "Renderer/Renderer.hpp"

#include "Core/Application.hpp"
#include "Renderer/D3D12/D3D12Texture.hpp"
#include "Core/FileSystem.hpp"
#include "Renderer/SharedRenderResources.hpp"

#include "Level/Registry/TransformComponent.hpp"
#include "Level/Registry/MeshRendererComponent.hpp"
#include "Level/Registry/LightComponent.hpp"
	
#include "Level/Level.hpp"

#include "Renderer/View.hpp"
#include "Renderer/Scene.hpp"

#include "Renderer/Graph/GraphBuilder.hpp"
#include "Renderer/Graph/Graph.hpp"
#include "Renderer/Graph/GraphTransientResourceCache.hpp"

#include "Renderer/ImGUIRenderer.hpp"
#include "Renderer/DebugRenderer.hpp"

#include "Renderer/StagingBuffer.hpp"

#include "Renderer/RenderPipeline/SkyboxRenderPipelineStage.hpp"
#include "Renderer/RenderPipeline/PBRRenderPipelineStage.hpp"
#include "Renderer/RenderPipeline/ColorspaceCorrectionRenderPipelinestage.hpp"
#include "Renderer/RenderPipeline/ShadowRenderPipelineStage.hpp"
#include "Renderer/RenderPipeline/DebugRendererPipelineStage.hpp"

#include "Renderer/D3D12/D3D12Resource.hpp"
#include "Renderer/D3D12/D3D12Buffer.hpp"


namespace Butterfly
{	
	inline void ClearRenderTarget(GraphBuilder& builder, Texture& renderTarget, Texture& depthTarget, const RenderSettings& renderSettings)
	{
		struct ClearPass{};
		builder.AllocParameters<ClearPass>();

		const glm::vec4 clearColor = renderSettings.BackgroundColor;

		builder.AddPass<ClearPass>("ClearRenderTargetPass", [clearColor, &renderTarget, &depthTarget] (const ClearPass& pass, D3D12CommandList& commandList)
		{
			RasterPassStartInfo startInfo;
			startInfo.RenderTarget = &renderTarget;
			startInfo.DepthStencil = &depthTarget;
			startInfo.ClearColor = clearColor;
			startInfo.DepthStencilLoadOp = LoadOP::Clear;
			startInfo.RenderTargetLoadOp = LoadOP::Clear;
			commandList.StartRenderPass(startInfo, "Clear Render Target: " + renderTarget.GetDebugName());
			commandList.EndRenderPass();
		});
	}

	inline void RenderViewport(GraphBuilder& builder, const SceneData& sceneData, ViewData& viewData, IViewportClient* client)
	{
		RenderSettings renderSettings = client->GetSettings();

		if(!renderSettings.ShouldBeRendered)
		{
			ClearRenderTarget(builder, *viewData.ColorTarget, *viewData.DepthTarget, renderSettings);
			return;
		}

		ClearRenderTarget(builder, *viewData.ColorTarget, *viewData.DepthTarget, renderSettings);
		SkyboxRenderPipelineStage::AddPass(builder, sceneData, viewData);
		ShadowRenderPipelineStage::AddPass(builder, sceneData, viewData);
		ForwardRenderPass::AddPass(builder, sceneData, viewData);
		ColorspaceCorrectionRenderPipelineStage::AddPass(builder, sceneData, viewData, renderSettings.ColorSpace);
		if(renderSettings.DrawDebugLines) DebugRendererPass::AddPass(builder, sceneData, viewData);
	}

	inline void WriteSceneDataToGPU(SceneData& sceneData, uint32_t frameIndex)
	{
		sceneData.Frames.Get(frameIndex).LightDataBuffer->Clear();
		sceneData.Frames.Get(frameIndex).ModelDataBuffer->Clear();
		sceneData.Frames.Get(frameIndex).MeshDataBuffer->Clear();
		sceneData.Frames.Get(frameIndex).DebugLineBuffer->Clear();

		for(const auto& object : sceneData.Objects)
		{
			GPUStructs::Mesh meshData;
			meshData.PositionBuffer = object.Mesh->GPUPositions->SRV().GetViewIndex();
			meshData.NormalBuffer = object.Mesh->GPUNormals ? object.Mesh->GPUNormals->SRV().GetViewIndex() : -1;
			meshData.TangentBuffer = object.Mesh->GPUTangents ? object.Mesh->GPUTangents->SRV().GetViewIndex() : -1;
			meshData.UVBuffer = object.Mesh->GPUUVs ? object.Mesh->GPUUVs->SRV().GetViewIndex() : -1;
			sceneData.Frames.Get(frameIndex).MeshDataBuffer->Data.push_back(meshData);

			GPUStructs::Model model;
			model.ModelMatrix = object.Transform;
			model.InverseModelMatrix = glm::inverse(model.ModelMatrix);
			model.NormalMatrix = glm::transpose(glm::inverse(model.ModelMatrix));
			if (object.Mesh->GetSDF())
			{
				model.SDFResolution = glm::vec4(object.Mesh->GetSDF()->GetSDFResolution(), 0.0f);
				model.SDFTextureIndex = object.Mesh->GetSDF()->GetSDFTexture()->SRV(SRVTextureViewInfo::Texture2D()).GetViewIndex();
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

		for(const auto& debugLine : sceneData.DebugLines)
		{
			GPUStructs::DebugLine debugLineData;
			debugLineData.Position = debugLine.Position;
			debugLineData.Color = debugLine.Color;
			
			sceneData.Frames.Get(frameIndex).DebugLineBuffer->Data.push_back(debugLineData);
		}

		sceneData.Frames.Get(frameIndex).LightDataBuffer->Write();
		sceneData.Frames.Get(frameIndex).MeshDataBuffer->Write();
		sceneData.Frames.Get(frameIndex).ModelDataBuffer->Write();
		sceneData.Frames.Get(frameIndex).DebugLineBuffer->Write();
	}

	inline void UpdateScene(const IScene* scene, SceneData& data, uint32_t frameIndex, D3D12CommandList& list)
	{
		data.FrameIndex = frameIndex;
		data.Objects.clear();
		data.Lights.clear();
		data.DebugLines.clear();
		SceneBuilder builder(data);
		scene->Gather(builder);

		data.DebugLines = Application::Get().GetRenderer().GetDebugRenderer().GetDebugDrawVertices();

		// TODO Temporary for now, should be its own thing.
		Application::Get().GetRenderer().GetDebugRenderer().ClearDebugDrawVertices();

		WriteSceneDataToGPU(data, frameIndex);
		data.Frames.Get(frameIndex).Materials.Validate();

		SkyboxPreperationPass::AddPass(data, list);
	}

	inline void UpdateViewport(IViewportClient* client, ViewData& data, const SceneData& sceneData, uint32_t frameIndex, uint32_t fenceValue)
	{
		BF_PROFILE_EVENT();

		glm::ivec2 viewportSize = client->GetViewportSize();
		viewportSize = glm::max(viewportSize, glm::ivec2(1, 1));

		if(!data.ColorTarget || data.ColorTarget->Width() != viewportSize.x || data.ColorTarget->Height() != viewportSize.y)
		{
			data.ColorTarget.reset();
			data.DepthTarget.reset();

			TextureDesc desc;
			desc.Width = viewportSize.x;
			desc.Height = viewportSize.y;
			desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
			data.ColorTarget = MakeRef<Texture>(desc);


			desc.Format = DXGI_FORMAT_D32_FLOAT;
			desc.ViewTypes = TextureDesc::DepthStencilable | TextureDesc::ShaderResource;
			data.DepthTarget = MakeRef<Texture>(desc);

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

		FrameDataBuffer->Data.MeshBuffer = sceneData.Frames.Get(frameIndex).MeshDataBuffer->SRV().GetViewIndex();
		FrameDataBuffer->Data.NumMeshes = static_cast<int>(sceneData.Frames.Get(frameIndex).MeshDataBuffer->Data.size());

		FrameDataBuffer->Data.ModelBuffer = sceneData.Frames.Get(frameIndex).ModelDataBuffer->SRV().GetViewIndex();
		FrameDataBuffer->Data.NumModels = static_cast<int>(sceneData.Frames.Get(frameIndex).ModelDataBuffer->Data.size());

		FrameDataBuffer->Data.LightBuffer = sceneData.Frames.Get(frameIndex).LightDataBuffer->SRV().GetViewIndex();
		FrameDataBuffer->Data.NumLights = static_cast<int>(sceneData.Frames.Get(frameIndex).LightDataBuffer->Data.size());

		FrameDataBuffer->Data.ShadowMapBuffer = data.ShadowMaps.SRV().GetViewIndex();
		FrameDataBuffer->Data.NumShadowMaps = static_cast<int>(data.ShadowMaps.GetNumShadowMaps());

		FrameDataBuffer->Data.MaterialBuffer = sceneData.Frames.Get(frameIndex).Materials.GetMaterialBuffer().SRV().GetViewIndex();
		FrameDataBuffer->Data.NumMaterials = static_cast<int>(sceneData.Frames.Get(frameIndex).Materials.GetNumMaterials());

		FrameDataBuffer->Data.CameraConstantData = data.Frames.Get(frameIndex).CameraDataBuffer->CBV().GetViewIndex();

		FrameDataBuffer->Write();
	};

	Renderer::Renderer()
	{
		BF_PROFILE_EVENT()

		for (int i = 0; i < NUM_RENDER_BUFFERS; ++i)
		{
			m_fenceValues.Get(i) = i;
			m_cmdList.Get(i) = MakeRef<D3D12CommandList>();
		}

		m_sharedRenderResources = MakeRef<SharedRenderResources>();

		m_imGUIRenderer = MakeRef<ImGUIRenderer>();
		m_debugRenderer = MakeRef<DebugRenderer>();
	}

	void Renderer::RegisterRendererExtention(IRendererExtention* extention)
	{
		if (std::find(m_rendererExtentions.begin(), m_rendererExtentions.end(), extention) == m_rendererExtentions.end())
		{
			m_rendererExtentions.push_back(extention);
		}
	}

	void Renderer::UnRegisterRendererExtention(IRendererExtention* extention)
	{
		m_rendererExtentions.erase(std::remove(m_rendererExtentions.begin(), m_rendererExtentions.end(), extention), m_rendererExtentions.end());
	}

	void Renderer::RegisterScene(const IScene* scene)
	{
		if (m_sceneData.find(scene) == m_sceneData.end())
		{
			m_sceneData[scene] = MakeRef<SceneData>();
		}
	}

	void Renderer::UnRegisterScene(const IScene* scene)
	{
		m_sceneData.erase(scene);
	}

	void Renderer::RegisterViewport(IViewportClient *client)
	{
		if (m_viewData.find(client) == m_viewData.end())
		{
			m_viewData[client] = MakeRef<ViewData>();
		}
	}

	void Renderer::UnRegisterViewport(IViewportClient *client)
	{
		m_viewData.erase(client);
	}

	ViewData *Renderer::GetViewportDateTemporary(IViewportClient *client)
	{
		if (m_viewData.find(client) != m_viewData.end())
		{
			return m_viewData[client].get();
		}
		return nullptr;
	}

	void Renderer::Render()
	{
		BF_PROFILE_FRAME("Renderer::Render");

		D3D12API()->Queue(QueueType::Direct).AwaitValue(m_fenceValues.Get(m_frameIndex));

		D3D12CommandList& cmdList = *m_cmdList.Get(m_frameIndex);
		cmdList.Reset();
		m_isRecording = true;

		while(!StagingBuffer::m_stagingBuffers.empty())
		{
			const auto& staging = StagingBuffer::m_stagingBuffers.front();
			GraphicsCommands::CopyStagingBuffer(cmdList, *staging);
			StagingBuffer::m_stagingBuffers.pop();
		}

		while(!StagingTextureBuffer::m_stagingTextureBuffers.empty())
		{
			const auto& stagingTexture= StagingTextureBuffer::m_stagingTextureBuffers.front();
			GraphicsCommands::CopyStagingTexture(cmdList, *stagingTexture);
			StagingTextureBuffer::m_stagingTextureBuffers.pop();
		}

		// Update all scenes and viewports for the current frame.
		for (auto &[scene, data] : m_sceneData)
		{
			UpdateScene(scene, *m_sceneData[scene], m_frameIndex, cmdList);
		}

		for (auto &[scene, data] : m_sceneData)
		{
			for (auto &[viewClient, viewData] : m_viewData)
			{
				if(scene == viewClient->GetScene())
				{
					UpdateViewport(viewClient, *viewData, *data, m_frameIndex, m_fenceValues.Get(m_frameIndex));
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

		// Record all commands to render all viewports.
		for (auto &[client, data] : m_viewData)
		{
			GraphBuilder builder(*data->Frames.Get(m_frameIndex).GraphResources);
			cmdList.BeginGPUMarker("View " + client->GetName());

			SceneData &sceneData = *m_sceneData[client->GetScene()];

			RenderViewport(builder, sceneData, *data, client);

			for(auto& extention : m_rendererExtentions)
			{
				ViewRenderContext context{*client, sceneData, *data};
				extention->OnRender(builder, context);
			}

			auto graph = builder.Create();
			graph->Execute(cmdList);
			delete graph;
			cmdList.EndGPUMarker();

			data->ColorTarget->Resource().TransitionAll(cmdList, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		}

		// (Re)create the output texture if it doesn't exist or if the window size has changed.
		if(!m_outputTexture || m_outputTexture->Width() != Application::Get().GetWindow().Width() || m_outputTexture->Height() != Application::Get().GetWindow().Height())
		{
			m_outputTexture.reset();
			TextureDesc desc;
			desc.Width = Application::Get().GetWindow().Width();
			desc.Height = Application::Get().GetWindow().Height();
			desc.Format = DXGI_FORMAT_R10G10B10A2_UNORM;
			desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource;
			m_outputTexture = MakeRef<Texture>(desc);
		}

		m_imGUIRenderer->Render(cmdList, *m_outputTexture);

		Application::Get().GetWindow().Context().RecordCopyToBackBuffer(*m_outputTexture, cmdList);
		cmdList.Close();

		D3D12API()->Queue(QueueType::Direct).Execute(cmdList);
		m_fenceValues.Get(m_frameIndex) = D3D12API()->Queue(QueueType::Direct).Signal();
		m_isRecording = false;

		// Present the final image to the screen.
		m_imGUIRenderer->Present();
		Application::Get().GetWindow().Context().Present();

		// Update the frame index for the next frame.
		m_frameIndex++;
		m_frameIndex = m_frameIndex % NUM_RENDER_BUFFERS;
	}

	Renderer::~Renderer()
	{
	}
}
