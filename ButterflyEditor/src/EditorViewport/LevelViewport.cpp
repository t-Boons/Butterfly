#include "EditorViewport/LevelViewport.hpp"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include "Core/EditorApplication.hpp"
#include "EditorViewport/EditorViewport.hpp"
#include "ImGUI/FontAwesomeIcons.hpp"
#include "ImGUI/ImGUIHelpers.hpp"
#include "Renderer/DebugRenderer.hpp"

namespace Butterfly
{
	glm::ivec2 WorldToViewport(const glm::vec3& worldPos, const glm::mat4& viewProjection, const glm::ivec2& viewportSize)
	{
		glm::vec4 clipSpacePos = viewProjection * glm::vec4(worldPos, 1.0f);
		glm::vec3 ndcSpacePos = glm::vec3(clipSpacePos) / clipSpacePos.w;
		glm::vec2 viewportPos;
		viewportPos.x = (ndcSpacePos.x * 0.5f + 0.5f) * viewportSize.x;
		viewportPos.y = (1.0f - (ndcSpacePos.y * 0.5f + 0.5f)) * viewportSize.y;
		return glm::ivec2(viewportPos);
	}

	class ObjectPickerPass
	{
	public:
		static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData, TextureReadback& objectPickerReadback)
		{
			BF_PROFILE_EVENT()

			struct ObjectPickerPassData
			{
				Texture* DepthStencil;
				Texture* RenderTarget;
			};

			auto params = builder.CreatePassParams<ObjectPickerPassData>();

			TextureDesc desc;
			desc.Format = DXGI_FORMAT_R32_UINT;
			desc.Width = viewData.Size.x;
			desc.Height = viewData.Size.y;
			desc.ViewTypes = TextureDesc::ViewType::RenderTargetable;
			params->RenderTarget = builder.CreateTransientTexture(desc, "R32 Viewport objectpicker");

			TextureDesc desc2;
			desc2.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
			desc2.Width = viewData.Size.x;
			desc2.Height = viewData.Size.y;
			desc2.ViewTypes = TextureDesc::ViewType::DepthStencilable;
			params->DepthStencil = builder.CreateTransientTexture(desc2, "DepthStencil Viewport objectpicker");


			builder.AddPass<ObjectPickerPassData>("RenderObjectPickerPass", params,
				[&sceneData, &viewData, &objectPickerReadback](const ObjectPickerPassData& data, D3D12CommandList& list)
				{
					list.StartRasterPass("RenderObjectPickerPass");

					list.SetRenderTargets({ .ColorTargets = { data.RenderTarget }, .DepthStencilTarget = data.DepthStencil });

					list.ClearRenderTargets({
						.ColorTarget = data.RenderTarget,
						.DepthStencilTarget = data.DepthStencil,
						.ClearColor = { 0.0f, 0.0f, 0.0f, 1.0f }
					});

					list.SetViewport(RenderViewport::FromTexture(*data.RenderTarget));

					GraphicsPSOInfo psoInfo;
					auto* shader = D3D12Device::GetOrCreateCombinedShader("ObjectPicker_vs_ps.hlsl");
					psoInfo.VertexShader = shader->GetVertexShader();
					psoInfo.PixelShader = shader->GetPixelShader();
					list.SetGraphicsPSO(psoInfo);

					for (const RenderProxy& renderObject : viewData.CulledRenderProxies.Data)
					{
						MeshAsset* mesh = renderObject.MeshAsset;
						ShaderVariableBuilder(list)
							.Add(mesh->GPUPositions->GetSRV())
							.Add(viewData.GetViewDataBuffer().GetCBV())
							.Add(sceneData.GetSceneDataBuffer().GetCBV())
							.Add(renderObject.ModelDataArrayIndex)
							.Add(static_cast<int>(renderObject.Entity)) // uint32_t Entity ID in registry.
							.Submit();

						list.SetIndexBuffer(*mesh->GPUIndices);
						list.DrawIndexedInstanced(renderObject.SubMesh.IndexCount, 1, renderObject.SubMesh.IndexOffset, 0, 0);
					}

					objectPickerReadback.Readback(list, *data.RenderTarget);

					list.EndRasterPass();
				});
		}
	};

	void LevelViewport::OnRender(GraphBuilder& builder, ViewRenderContext& context)
	{
		BF_PROFILE_EVENT()
		ObjectPickerPass::AddPass(builder, context.SceneData, context.ViewData, *m_objectPickerReadback);
	}

	LevelViewport::LevelViewport()
	{
		Application::Get().GetRenderer().GetForwardRenderer().RegisterViewport(this);
		Application::Get().GetRenderer().GetForwardRenderer().RegisterRendererExtention(this);

		m_objectPickerReadback = MakeScope<TextureReadback>(D3D12Device::Get());
	}

	LevelViewport::~LevelViewport()
	{
		Application::Get().GetRenderer().GetForwardRenderer().UnRegisterViewport(this);
		Application::Get().GetRenderer().GetForwardRenderer().UnRegisterRendererExtention(this);
	}

	void LevelViewport::OnTick()
	{
		BF_PROFILE_EVENT()

		m_spectatorCam.Tick(Application::Get().GetWindow().GetInput(), Application::Get().GetTime().GetDeltaTime());
		m_cameraData.ViewProjection = m_spectatorCam.GetCamera().GetViewProjectionMatrix();
		m_cameraData.CameraPosition = m_spectatorCam.GetCamera().GetPosition();
		m_cameraData.InverseView = glm::transpose(glm::inverse(m_spectatorCam.GetCamera().GetViewMatrix()));
		m_cameraData.InverseProjection = glm::transpose(glm::inverse(m_spectatorCam.GetCamera().GetProjectionMatrix()));
		m_cameraData.Near = m_spectatorCam.GetCamera().GetNear();
		m_cameraData.Far = m_spectatorCam.GetCamera().GetFar();
	}

	void LevelViewport::RenderGrid()
	{
		if (m_gridVisible)
		{
			glm::vec3 position = m_spectatorCam.GetCamera().GetPosition();
			position.x = std::round(position.x);
			position.y = std::round(position.y);
			position.z = std::round(position.z);

			const uint32_t gridLineCount = 64;
			const glm::vec4 color(0.3f, 0.3f, 0.3f, 0.1f);

			for (int i = position.x - gridLineCount; i <= position.x + gridLineCount; ++i)
			{
				Application::Get().GetRenderer().GetDebugRenderer().DrawLine(glm::vec3(i, 0, position.z - gridLineCount), glm::vec3(i, 0, position.z + gridLineCount), color);
			}

			for (int i = position.z - gridLineCount; i <= position.z + gridLineCount; ++i)
			{
				Application::Get().GetRenderer().GetDebugRenderer().DrawLine(glm::vec3(position.x - gridLineCount, 0, i), glm::vec3(position.x + gridLineCount, 0, i), color);
			}
		}
	}
	
	void LevelViewport::RenderReflectionProbeBoxes()
	{
		auto view = Application::Get().GetLevel().GetEntityRegistry().view<ReflectionProbeComponent, TransformComponent>();
		for (auto [entity, reflectionProbe, transform] : view.each())
		{
			const glm::vec3 probeCenter = transform.GetPosition();
			const glm::vec3 extent = glm::max(glm::abs(transform.GetScale()), glm::vec3(0.0001f));

			const AABB worldBounds{ probeCenter - extent * 0.5f, probeCenter + extent * 0.5f };
			const glm::vec4 color(0.0f, 0.5f, 1.0f, 1.0f);

			Application::Get().GetRenderer().GetDebugRenderer().DrawBox(worldBounds.Min, worldBounds.Max, color);
		}
	}

	void LevelViewport::RenderObjectBoundingBoxes()
	{
		if (m_boundingBoxesVisible)
		{
			if (Application::Get().GetLevel().GetEntityRegistry().view<CameraComponent>().size() == 0)
			{
				return;
			}

			if (EditorApplication::Get().GetEditorViewport().m_selectedEntity)
			{
				const CameraComponent* camera = EditorApplication::Get().GetEditorViewport().m_selectedEntity.TryGetComponent<CameraComponent>();

				if (!camera)
				{
					return;
				}

				const TransformComponent& cameraTransform = EditorApplication::Get().GetEditorViewport().m_selectedEntity.GetComponent<TransformComponent>();
				Frustum frustum;
				frustum.Projection = camera->GetViewprojectionMatrrix(cameraTransform.GetPosition(), cameraTransform.GetRotation());
				frustum.UpdatePlanes();
				auto view = Application::Get().GetLevel().GetEntityRegistry().view<TransformComponent, MeshRendererComponent>();
				for (auto [entity, transform, meshRenderer] : view.each())
				{
					if (!meshRenderer.GetMeshHandle())
					{
						continue;
					}

					const MeshAsset* mesh = Application::Get().GetAssetManager().Resolve<MeshAsset>(meshRenderer.GetMeshHandle());
					const glm::mat4 modelMatrix = transform.GetWorldMatrix();

					for (const auto& subm : mesh->GetSubMeshes())
					{
						const std::array<glm::vec3, 8> corners = subm.SubBounds.GetCorners();

						AABB worldAABB{};

						for (const glm::vec3& corner : corners)
						{
							const glm::vec3 worldCorner = glm::vec3(modelMatrix * glm::vec4(corner, 1.0f));
							worldAABB.ExpandToFit(worldCorner);
						}

						const bool intersects = worldAABB.IntersectsFrustum(frustum);

						const glm::vec4 color = intersects
							? glm::vec4(1.0f, 1.0f, 0.0f, 1.0f)
							: glm::vec4(0.0f, 1.0f, 0.0f, 1.0f);

						Application::Get().GetRenderer().GetDebugRenderer().DrawBox(worldAABB.Min, worldAABB.Max, color);
					}
				}
			}
		}
	}

	void LevelViewport::RenderSplines()
	{
		auto view = Application::Get().GetLevel().GetEntityRegistry().view<SplineComponent, TransformComponent>();
		for (auto [entity, camSpline, transform] : view.each())
		{
			constexpr int numSegmentIterations = 8;

			const glm::mat4 worldMatrix = transform.GetWorldMatrix();
			const CubicSpline& spline = camSpline.GetSpline();
			const uint32_t numSegments = spline.NumSegments();
			for (uint32_t i = 0; i <  numSegments; i++) for(uint32_t j = 0; j < numSegmentIterations; j++)
			{
				const glm::vec3 start = spline.GetSplinePositionFromSegment(i, static_cast<float>(j) / numSegmentIterations);
				const glm::vec3 end = spline.GetSplinePositionFromSegment(i, static_cast<float>(j + 1) / numSegmentIterations);
				const glm::vec3 startWorld = glm::vec3(worldMatrix * glm::vec4(start, 1.0f));
				const glm::vec3 endWorld = glm::vec3(worldMatrix * glm::vec4(end, 1.0f));
				Application::Get().GetRenderer().GetDebugRenderer().DrawLine(startWorld, endWorld, glm::vec4(0.0f, 1.0f, 1.0f, 0.75f));
			}
		}
	}

	void LevelViewport::OnResize(const glm::ivec2& size)
	{
		auto p = m_spectatorCam.GetCamera().GetProjection();
		p.AspectRatio = static_cast<float>(size.x) / static_cast<float>(size.y);
		m_spectatorCam.GetCamera().SetProjection(p);
	}

	void LevelViewport::OnRenderImGUI()
	{
		BF_PROFILE_EVENT()


		RenderGrid();
		RenderObjectBoundingBoxes();
		RenderReflectionProbeBoxes();	
		RenderSplines();

		ImGuiDockNodeFlags dockspaceFlags = ImGuiDockNodeFlags_NoWindowMenuButton;
		ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), dockspaceFlags);

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBackground);
		const ImVec2 startCursorPos = ImGui::GetCursorPos();

		// Delete selected entity.
		if (ImGui::IsKeyPressed(ImGuiKey_Delete) && ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows))
		{
			if (EditorApplication::Get().GetEditorViewport().m_selectedEntity)
			{
				EditorApplication::Get().GetEditorViewport().m_selectedEntity.Destroy();
			}
			EditorApplication::Get().GetEditorViewport().m_selectedEntity = Entity();
		}
		
		const auto& viewInfo = Application::Get().GetRenderer().GetForwardRenderer().GetViewportDateTemporary(this);
		ImTextureID output =  (ImTextureID)(uintptr_t)D3D12Device::Get().GetDescriptorAllocatorSrvCbvUav().GetGpuHandleFromHandle(viewInfo->ColorTarget->GetSRV(SRVTextureViewInfo::Texture2D()).GetViewIndex()).ptr;
		m_viewportSize = {ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y};
		ImGui::Image(output, ImGui::GetContentRegionAvail());

		if (ImGui::IsKeyPressed(ImGuiKey_W) && !ImGui::IsMouseDown(ImGuiMouseButton_Right))
		{
			m_currentOperation = ImGuizmo::TRANSLATE;
		}
		if (ImGui::IsKeyPressed(ImGuiKey_E) && !ImGui::IsMouseDown(ImGuiMouseButton_Right))
		{
			m_currentOperation = ImGuizmo::ROTATE;
		}
		if (ImGui::IsKeyPressed(ImGuiKey_R) && !ImGui::IsMouseDown(ImGuiMouseButton_Right))
		{
			m_currentOperation = ImGuizmo::SCALE;
		}


		if (EditorApplication().Get().GetEditorViewport().m_selectedEntity)
		{
			const ImVec2 size = ImGui::GetItemRectSize();
			const ImVec2 position = ImGui::GetItemRectMin();

			ImGuizmo::SetDrawlist();
			ImGuizmo::SetRect(position.x, position.y, size.x, size.y);

			TransformComponent& entityTransform = EditorApplication().Get().GetEditorViewport().m_selectedEntity.GetComponent<TransformComponent>();


			glm::mat4 changableMatrix = entityTransform.GetWorldMatrix();
			ImGuizmo::Manipulate(
				&m_spectatorCam.GetCamera().GetViewMatrix()[0][0],
				&m_spectatorCam.GetCamera().GetProjectionMatrix()[0][0],
				m_currentOperation,
				m_objectMovementSpace == ObjectMovementSpace::World ? ImGuizmo::WORLD : ImGuizmo::LOCAL,
				&changableMatrix[0][0]
			);

			if (ImGuizmo::IsUsing())
			{
				entityTransform.SetWorldMatrix(changableMatrix);
			}
		}


		// Toolbar.
		ImGui::PushFont(ImGui::GetIO().Fonts->Fonts[1]);
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.4, 0.4, 0.5, 1));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.5, 0.5, 0.6, 1));
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.2, 0.2, 0.4, 1));
		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);

		ImGui::SetCursorPos({startCursorPos.x + 5, startCursorPos.y + 5});
		const ImVec2 toolbarMin = {ImGui::GetCursorScreenPos().x - 3, ImGui::GetCursorScreenPos().y - 3};
		const ImVec2 toolbarMax = { toolbarMin.x + 20 + 10 + 20 + 1 + 20 + 1 + 20 + 6, toolbarMin.y + 20 + 6 };
		const bool hoveringToolbar = ImGui::IsMouseHoveringRect(toolbarMin, toolbarMax);
		ImGui::GetWindowDrawList()->AddRectFilled(toolbarMin, toolbarMax, IM_COL32(0, 0, 0, hoveringToolbar ? 100 : 50), 4.0f);

		{
			const ImVec2 buttonSize = ImVec2(20, 20);
			const std::string buttonText = m_objectMovementSpace == ObjectMovementSpace::World ? FontAwesome::Globe : FontAwesome::Cube;
			// Tool overlay.
			if (ImGui::Button(buttonText.c_str(), buttonSize))
			{
				if (m_objectMovementSpace == ObjectMovementSpace::Local)
					m_objectMovementSpace = ObjectMovementSpace::World;
				else
					m_objectMovementSpace = ObjectMovementSpace::Local;
			}
		}
		ImGui::SameLine(0.0f, 10);
		{
			const ImVec2 buttonSize = ImVec2(20, 20);

			const auto pressedColor = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
			const auto normalColor = ImGui::GetStyleColorVec4(ImGuiCol_Button);

			ImGui::PushStyleColor(ImGuiCol_Button, m_currentOperation == ImGuizmo::TRANSLATE ? pressedColor : normalColor);

			if (ImGui::Button(FontAwesome::LeftRight, buttonSize))
			{
				m_currentOperation = ImGuizmo::TRANSLATE;
			}
			ImGui::PopStyleColor();

			ImGui::SameLine(0.0f, 1.0f);

			ImGui::PushStyleColor(ImGuiCol_Button, m_currentOperation == ImGuizmo::ROTATE ? pressedColor : normalColor);
			if (ImGui::Button(FontAwesome::Rotate, buttonSize))
			{
				m_currentOperation = ImGuizmo::ROTATE;
			}
			ImGui::PopStyleColor();

			ImGui::SameLine(0.0f, 1.0f);

			ImGui::PushStyleColor(ImGuiCol_Button, m_currentOperation == ImGuizmo::SCALE ? pressedColor : normalColor);
			if (ImGui::Button(FontAwesome::Expand, buttonSize))
			{
				m_currentOperation = ImGuizmo::SCALE;
			}
			ImGui::PopStyleColor();
		}
		ImGui::SameLine(0.0f, 10);
		{
			const auto& viewInfo = Application::Get().GetRenderer().GetForwardRenderer().GetViewportDateTemporary(this);
			ImGui::Text("RENDERED OBJECTS: %d OUT OF %d", viewInfo->CulledRenderProxies.Data.size(), viewInfo->MeshesInLevel);
		}
		ImGui::PopFont();
		ImGui::PopStyleColor(3);
		ImGui::PopStyleVar();

		if (m_gizmosVisible)
		{
			// Draw icons.
			const glm::ivec2 viewportOffset = glm::ivec2(ImGui::GetWindowPos().x, ImGui::GetWindowPos().y) + glm::ivec2(ImGui::GetWindowContentRegionMin().x, ImGui::GetWindowContentRegionMin().y);
			float iconSize = 24.0f;
			ImFont* font = ImGui::GetIO().Fonts->Fonts[2];

			ImGui::PushFont(font, iconSize);

			for (const auto& [entity, camera, transform] : Application::Get().GetLevel().GetEntityRegistry().view<CameraComponent, TransformComponent>().each())
			{
				glm::ivec2 screenPos = WorldToViewport(transform.GetPosition(), m_spectatorCam.GetCamera().GetViewProjectionMatrix(), GetViewportSize());
				screenPos += viewportOffset;

				const char* icon = FontAwesome::VideoCamera;
				ImVec2 textSize = ImGui::CalcTextSize(icon);

				const ImVec2 iconPos = ImVec2(screenPos.x - textSize.x * 0.5f, screenPos.y - textSize.y * 0.5f);

				ImGui::GetWindowDrawList()->AddText(iconPos, IM_COL32(255, 255, 255, 180), icon);
			}

			for (const auto& [entity, light, transform] : Application::Get().GetLevel().GetEntityRegistry().view<LightComponent, TransformComponent>().each())
			{
				glm::ivec2 screenPos = WorldToViewport(transform.GetPosition(), m_spectatorCam.GetCamera().GetViewProjectionMatrix(), GetViewportSize());
				screenPos += viewportOffset;

				const char* icon = FontAwesome::Lightbulb;
				ImVec2 textSize = ImGui::CalcTextSize(icon);

				const ImVec2 iconPos = ImVec2(screenPos.x - textSize.x * 0.5f, screenPos.y - textSize.y * 0.5f);

				ImGui::GetWindowDrawList()->AddText(iconPos, IM_COL32(255, 255, 255, 180), icon);

				Application::Get().GetRenderer().GetDebugRenderer().DrawLine(transform.GetPosition(), transform.GetPosition() + transform.GetForward() * 2.0f, glm::vec4(1.0f, 1.0f, 0.0f, 1.0f));
			}

			ImGui::PopFont();

			// Draw selected entity primtives.
			if (EditorApplication::Get().GetEditorViewport().m_selectedEntity && m_gizmosVisible)
			{
				if (CameraComponent* camera = EditorApplication::Get().GetEditorViewport().m_selectedEntity.TryGetComponent<CameraComponent>())
				{
					TransformComponent& transform = EditorApplication::Get().GetEditorViewport().m_selectedEntity.GetComponent<TransformComponent>();
					Application::Get().GetRenderer().GetDebugRenderer().DrawFrustum(camera->GetViewprojectionMatrrix(transform.GetPosition(), transform.GetRotation()), glm::vec4(1.0f, 1.0f, 0.0f, 0.5f));
				}
			}
		}

		// Object selection.
		const glm::ivec2 mousePos = glm::ivec2(ImGui::GetMousePos().x, ImGui::GetMousePos().y);
		const glm::ivec2 contentPos = glm::ivec2(ImGui::GetWindowPos().x, ImGui::GetWindowPos().y) + glm::ivec2(ImGui::GetWindowContentRegionMin().x, ImGui::GetWindowContentRegionMin().y);
		const glm::ivec2 relativePos = mousePos - contentPos;
		const glm::uvec2 readPixelPos = glm::uvec2(relativePos.x, relativePos.y);
		const bool readbackPixelInRange = readPixelPos.x >= 0 && readPixelPos.y >= 0 && readPixelPos.x < GetViewportSize().x && readPixelPos.y < GetViewportSize().y;

		if (readbackPixelInRange)
		{

			if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGuizmo::IsOver() && !hoveringToolbar)
			{
				m_objectPickerReadback->RequestPixel(readPixelPos);
			}

			uint32_t readbackID = 0;
			const bool result = m_objectPickerReadback->TryGetResult(readbackID);

			if (result)
			{
				BF_LOG_INFO("Readback ID: %u", readbackID);

				if (readbackID > 0)
				{
					// We do -1 because the rendered readbackID increments the entity count by 1 for entity 0.
					// Thus entity 0 is entity 1
					const uint32_t levelEntityID = readbackID - 1;

					EditorApplication::Get().GetEditorViewport().m_selectedEntity = static_cast<entt::entity>(levelEntityID);
					BF_LOG_INFO("Selected entity: %u", levelEntityID);
				}
				else
				{
					EditorApplication::Get().GetEditorViewport().m_selectedEntity = Entity();
				}
			}
		}
		ImGui::PopStyleVar(2);
		ImGui::End();
	}
}
