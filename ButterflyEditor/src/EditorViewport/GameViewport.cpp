#include "EditorViewport/GameViewport.hpp"

#include "Core/EditorApplication.hpp"
#include "Core/GraphicsSystem.hpp"
#include "EditorViewport/EditorViewport.hpp"

namespace Butterfly
{
	GameViewport::GameViewport()
	{
		Application::Get().GetGraphicsSystem().GetRenderer().RegisterViewport(this);
	}

	GameViewport::~GameViewport()
	{
		Application::Get().GetGraphicsSystem().GetRenderer().UnRegisterViewport(this);
	}

	void GameViewport::OnRenderImGUI()
	{
		BF_PROFILE_EVENT()

		const std::string windowName = GetName();
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::Begin(windowName.c_str(), nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBackground);

		const auto& viewInfo = Application::Get().GetGraphicsSystem().GetRenderer().GetViewportDateTemporary(this);
		ImTextureID output =  (ImTextureID)(uintptr_t)D3D12Device::Get().GetDescriptorAllocatorSrvCbvUav().GpuHandleFromHandle(viewInfo->ColorTarget->SRV(SRVTextureViewInfo::Texture2D()).GetViewIndex()).ptr;
		m_viewportSize = {ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y};
		ImGui::Image(output, ImGui::GetContentRegionAvail());

		if (!m_hasCamera)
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
