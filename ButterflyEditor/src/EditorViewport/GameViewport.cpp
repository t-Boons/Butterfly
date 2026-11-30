#include "EditorViewport/GameViewport.hpp"

#include "Core/EditorApplication.hpp"
#include "EditorViewport/EditorViewport.hpp"

namespace Butterfly
{
	GameViewport::GameViewport()
	{
		Application::Get().GetRenderer().RegisterViewport(this);
	}

	GameViewport::~GameViewport()
	{
		Application::Get().GetRenderer().UnRegisterViewport(this);
	}

	void GameViewport::OnTick()
	{
	}

	void GameViewport::OnPreRender()
	{
		BF_PROFILE_EVENT()

		if (SkyboxRenderPipelineStage* srps = Application::Get().GetRenderer().GetViewportDateTemporary(this)->Pipeline->TryGetStage<SkyboxRenderPipelineStage>())
		{
			auto view = Application::Get().GetLevel().GetEntityRegistry().view<SkyboxComponent>();
			auto first = view.begin();
			if (first != view.end())
			{
				SkyboxComponent& sb = view.get<SkyboxComponent>(*first);
				srps->Update(&sb);
			}
			else
			{
				srps->Update(nullptr);
			}
		}
	}

	void GameViewport::OnImGuiUpdate()
	{
		BF_PROFILE_EVENT()

		const std::string windowName = GetName();
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::Begin(windowName.c_str(), nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBackground);

		// Viewport rendering.
		//Application::Get().GetRenderer().ImGUIImage(m_viewport);

		if (!m_oldCameraFound)
		{
			const ImVec2 textSize = ImGui::CalcTextSize("NO CAMERA");
			const ImVec2 windowSize = ImGui::GetWindowSize();
			const ImVec2 windowPos = ImGui::GetWindowPos();
			ImGui::GetWindowDrawList()->AddText(ImVec2(windowPos.x + (windowSize.x - textSize.x) * 0.5f, windowPos.y + (windowSize.y - textSize.y) * 0.5f), IM_COL32(255, 225, 225, 255), "NO CAMERA");
		}

		ImGui::PopStyleVar(2);
		ImGui::End();
	}
}
