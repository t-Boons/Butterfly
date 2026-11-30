#include "Renderer/Renderer.hpp"

#include "imgui/imgui_impl_dx12.h"
#include "imgui/imgui_impl_glfw.h"

#include "Core/Application.hpp"
#include "Renderer/D3D12Texture.hpp"
#include "Renderer/RenderPipeline/RenderPipeline.hpp"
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

namespace Butterfly
{	
	inline void WriteSceneDataToGPU(SceneData& sceneData, uint32_t frameIndex)
	{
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

		sceneData.Frames.Get(frameIndex).LightDataBuffer->Write();
		sceneData.Frames.Get(frameIndex).MeshDataBuffer->Write();
		sceneData.Frames.Get(frameIndex).ModelDataBuffer->Write();
	}
	
	inline void UpdateScene(const IScene* scene, SceneData& data, uint32_t frameIndex)
	{
		data.Clear();
		data.FrameIndex = frameIndex;
		SceneBuilder builder(data);
		scene->Gather(builder);
		WriteSceneDataToGPU(data, frameIndex);
		data.Frames.Get(frameIndex).Materials.Validate();
	}

	inline void UpdateViewport(const IViewportClient* client, ViewData& data, const SceneData& sceneData, uint32_t frameIndex, uint32_t fenceValue)
	{
		BF_PROFILE_EVENT();

		if(!data.ColorTarget)
		{
			TextureDesc desc;
			desc.Width = client->GetViewportSize().x;
			desc.Height = client->GetViewportSize().y;
			desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
			data.ColorTarget = MakeRef<Texture>(desc);


			desc.Format = DXGI_FORMAT_D32_FLOAT;
			desc.ViewTypes = TextureDesc::DepthStencilable | TextureDesc::ShaderResource;
			data.DepthTarget = MakeRef<Texture>(desc);
		}

		data.FrameIndex = frameIndex;
		data.FenceValue = fenceValue;
		data.Size = client->GetViewportSize();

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

		TextureDesc desc;
		desc.Width = Application::Get().GetWindow().Width();
		desc.Height = Application::Get().GetWindow().Height();
		desc.Format = DXGI_FORMAT_R10G10B10A2_UNORM;
		desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource;
		m_outputTexture = MakeRef<Texture>(desc);

		for (int i = 0; i < NUM_RENDER_BUFFERS; ++i)
		{
			m_fences.Get(i) = MakeRef<D3D12Fence>();
			m_cmdList.Get(i) = MakeRef<D3D12CommandList>();
		}

		m_sharedRenderResources = MakeRef<SharedRenderResources>();

		ImGui::CreateContext();

		ImGuizmo::SetImGuiContext(ImGui::GetCurrentContext());

		ImGuiIO& io = ImGui::GetIO();
		io.IniFilename = "Editor/DefaultLayout.ini";

		{
			ImFontConfig config;
			config.PixelSnapH = true;

			const std::filesystem::path filepath = FileSystem::EngineAssetDirectory() / "Fonts/Roboto-Regular.ttf";

			BF_CORE_ASSERT(
				FileSystem::Exists(filepath),
				"Renderer::Renderer: Font file does not exist: %s",
				filepath.c_str()
			);

			io.Fonts->AddFontFromFileTTF(filepath.string().c_str(), 14.0f, &config);
		}

		{
			ImFontConfig config;
			config.PixelSnapH = true;

			static const ImWchar iconRanges[] = { 0xf000, 0xf8ff, 0 };

			const std::filesystem::path filepath = FileSystem::EngineAssetDirectory() / "Fonts/Font_Awesome_7_Free-Solid-900.otf";
			BF_CORE_ASSERT(std::filesystem::exists(filepath), "Renderer::Renderer: Font file does not exist: %s", filepath.c_str());

			io.Fonts->AddFontFromFileTTF(filepath.string().c_str(), 9.0f, &config, iconRanges);
			io.Fonts->AddFontFromFileTTF(filepath.string().c_str(), 128.0f, &config, iconRanges);
		}

		io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
		io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
		io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
		ImGui_ImplGlfw_InitForOther(Application::Get().GetWindow().GLFWWindow(), true);

		ImGui_ImplDX12_InitInfo init_info{};
		init_info.Device = D3D12API()->Device();
		init_info.NumFramesInFlight = NUM_RENDER_BUFFERS;
		init_info.RTVFormat = DXGI_FORMAT_R10G10B10A2_UNORM;
		init_info.SrvDescriptorHeap = D3D12API()->DescriptorAllocatorSrvCbvUav()->Heap().Get();
		init_info.CommandQueue = D3D12API()->Queue(QueueType::Direct)->D3D12Queue();

		init_info.SrvDescriptorAllocFn =
			[](ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE* cpu, D3D12_GPU_DESCRIPTOR_HANDLE* gpu)
			{
				const uint32_t handle = D3D12API()->DescriptorAllocatorSrvCbvUav()->Allocate();
				*cpu = D3D12API()->DescriptorAllocatorSrvCbvUav()->CpuHandleFromHandle(handle);
				*gpu = D3D12API()->DescriptorAllocatorSrvCbvUav()->GpuHandleFromHandle(handle);
			};

		init_info.SrvDescriptorFreeFn =
			[](ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE cpu, D3D12_GPU_DESCRIPTOR_HANDLE gpu)
			{
				const uint32_t handle = D3D12API()->DescriptorAllocatorSrvCbvUav()->HandleFromGpuHandle(gpu);
				D3D12API()->DescriptorAllocatorSrvCbvUav()->FreeHandle(handle);
			};

		ImGui_ImplDX12_Init(&init_info);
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

		D3D12Fence& fence = *m_fences.Get(m_frameIndex);
		fence.Wait();

		D3D12CommandList& cmdList = *m_cmdList.Get(m_frameIndex);
		cmdList.Reset();

		for (auto &[scene, data] : m_sceneData)
		{
			UpdateScene(scene, *m_sceneData[scene], m_frameIndex);
		}

		for (auto &[scene, data] : m_sceneData)
		{
			for (auto &[viewClient, viewData] : m_viewData)
			{
				if(scene == viewClient->GetScene())
				{
					UpdateViewport(viewClient, *viewData, *data, m_frameIndex, fence.FenceValue());
				}
			}
		}

		{
			BF_PROFILE_EVENT("Renderer::Render: ImGUI");

			// New ImGUI Frame.
			ImGui_ImplDX12_NewFrame();
			ImGui_ImplGlfw_NewFrame();
			ImGui::NewFrame();
			ImGuizmo::BeginFrame();

			ImGuiRender.Broadcast();

			for (auto& [client, data] : m_viewData)
			{
				client->OnImGuiUpdate();
			}
		}

		{
			BF_PROFILE_EVENT("Renderer::Render Viewports PreRender");

			// Pre-render all viewports.
			for (auto& [client, data] : m_viewData)
			{
				client->OnPreRender();
			}
		}

		{
			BF_PROFILE_EVENT("Renderer::Render Viewports Render");

			// Record all commands to render all viewports.
			for (auto& [client, data] : m_viewData)
			{
				GraphBuilder builder(*data->Frames.Get(m_frameIndex).GraphResources);

				cmdList.BeginGPUMarker("Viewport " + client->GetName());

				SceneData& sceneData = *m_sceneData[client->GetScene()];
				data->Pipeline->RecordPasses(builder, sceneData, *data);
				client->OnRender();


				auto graph = builder.Create();
				graph->Execute(cmdList);
				delete graph;
				cmdList.EndGPUMarker();

				data->ColorTarget->Resource()->TransitionAll(cmdList, D3D12_RESOURCE_STATE_GENERIC_READ);
			}
		}

		{
			// Submit all ImGUI and viewport render commands to the GPU.
			BF_PROFILE_EVENT("Renderer::Render: Render Submit");
			ImGui::Render();


			RasterPassStartInfo passInfo;
			passInfo.RenderTarget = m_outputTexture.get();
			passInfo.RenderTargetLoadOp = LoadOP::Load;
			cmdList.StartRenderPass(passInfo, "ImGUI Render");
			ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), cmdList.List());
			Application::Get().GetWindow().Context().RecordCopyToBackBuffer(*m_outputTexture->Resource(), cmdList);

			cmdList.EndRenderPass();

			cmdList.Close();

			D3D12API()->Queue(QueueType::Direct)->Execute(cmdList);
			fence.Signal(*D3D12API()->Queue(QueueType::Direct));
		}

		{
			BF_PROFILE_EVENT("Renderer::Render Viewports PostRender");

			// Post render all viewports.
			for (auto& [client, data] : m_viewData)
			{
				client->OnPostRender();
			}
		}
		
		// Present the final image to the screen.
		Application::Get().GetWindow().Context().Present();

		// Update ImGUI viewports outside of the screen.
		if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
		{
			ImGui::UpdatePlatformWindows();
			ImGui::RenderPlatformWindowsDefault();
		}

		// Update the frame index for the next frame.
		m_previousFrame = m_frameIndex;
		m_frameIndex++;
		m_frameIndex = m_frameIndex % NUM_RENDER_BUFFERS;
	}

	Renderer::~Renderer()
	{
		ImGui_ImplDX12_Shutdown();
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext();
	}
}