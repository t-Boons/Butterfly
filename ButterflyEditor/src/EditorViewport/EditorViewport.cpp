#include "EditorViewport/EditorViewport.hpp"
#include "ImGui/ImGUIHelpers.hpp"
#include "Core/EditorApplication.hpp"
#include "EditorViewport/ThumbnailProcessor.hpp"
#include "EditorViewport/EditorViewportExtention.hpp"
#include "EditorViewport/LevelViewport.hpp"
#include "EditorViewport/LevelHierarchy.hpp"
#include "EditorViewport/EntityProperties.hpp"
#include "EditorViewport/AssetLibrary.hpp"
#include "EditorViewport/MenuBar.hpp"
#include "EditorViewport/GameViewport.hpp"

namespace Butterfly
{
	EditorViewport::EditorViewport()
	{
		m_ImGUIRenderReceiver.Subscribe(Application::Get().GetRenderer().GetImGUIRenderer().ImGUIBuildUI, BF_BIND_FUNC(&EditorViewport::OnRenderImGUI));

		m_viewportExtentions.push_back(MakeScope<LevelViewport>());
		m_viewportExtentions.push_back(MakeScope<LevelHierarchy>());
		m_viewportExtentions.push_back(MakeScope<EntityProperties>());
		m_viewportExtentions.push_back(MakeScope<AssetLibrary>());
		m_viewportExtentions.push_back(MakeScope<MenuBar>());
		m_viewportExtentions.push_back(MakeScope<GameViewport>());
	}

	EditorViewport::~EditorViewport() = default;

	void EditorViewport::Tick()
	{
		BF_PROFILE_EVENT()

		// Application ticks the editor after the renderer has finished the frame.
		if (m_pendingLevelPath)
		{
			auto path = std::move(*m_pendingLevelPath);
			m_pendingLevelPath.reset();
			Application::Get().GetLevel().SetActiveLevel(Level::DeserializeFromFilePath(path));
			m_selectedEntity = Entity();
		}

		for (auto& ext : m_viewportExtentions)
		{
			ext->OnTick();
		}

		if (Application::Get().GetWindow().GetInput().IsKeyDown(BFB_F11))
		{
			Application::Get().GetWindow().SetFullscreen(!Application::Get().GetWindow().GetFullscreen());
		}

		if (Application::Get().GetWindow().GetInput().IsKeyDown(BFB_Y))
		{
			Application::Get().GetLevel().SaveCopyOfCurrentLevel();
		}
				if (Application::Get().GetWindow().GetInput().IsKeyDown(BFB_U))
		{
			Application::Get().GetLevel().SaveCurrentLevel();
		}
	}

	void EditorViewport::RunBeforeImGuiRender(const std::function<void()>& func)
	{
		m_runBeforeImGuiRender.push(func);
	}

	void EditorViewport::QueueLevelLoad(const std::filesystem::path& path)
	{
		m_pendingLevelPath = path;
	}

	void EditorViewport::OnRenderImGUI()
	{
		BF_PROFILE_EVENT()

		while (!m_runBeforeImGuiRender.empty())
		{
			m_runBeforeImGuiRender.front()();
			m_runBeforeImGuiRender.pop();
		}

		for (auto& ext : m_viewportExtentions)
		{
			ext->OnRenderImGUI();
		}
	}
}
