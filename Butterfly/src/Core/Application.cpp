#include "Core/Application.hpp"
#include "Core/JobSystem.hpp"
#include "Core/Time.hpp"
#include "Level/Level.hpp"
#include "Asset/AssetManager.hpp"
#include "Core/GraphicsSystem.hpp"
#include "Core/Window.hpp"

namespace Butterfly
{
	Application::Application() = default;
	Application::~Application() = default;

	void Application::Init()
	{
		BF_PROFILE_EVENT()

		m_running = true;
		s_instance = this;

		m_time = MakeScope<Time>();
		m_jobSystem = MakeScope<JobSystem>();

		m_assetManager = MakeScope<AssetManager>();
		m_window = MakeScope<Window>("Butterfly Renderer", 1280, 720);
		m_graphicsSystem = MakeScope<GraphicsSystem>(*m_window);

		m_level = MakeScope<LevelManager>();

		if (m_applicationExtention)
		{
			m_applicationExtention->OnInit();
		}

		while (m_running)
		{
			Tick();
		}
	}

	void Application::Tick()
	{
		m_time->Tick();
		m_level->Tick();
		m_assetManager->Tick();
		
		m_window->Tick();
		m_graphicsSystem->Render();

		if (m_applicationExtention)
		{
			m_applicationExtention->OnTick();
		}

		if (m_window->ShouldClose())
		{
			Quit();
		}
	}

	void Application::Quit()
	{
		m_running = false;
		if (m_applicationExtention)
		{
			m_applicationExtention->OnShutdown();
			m_applicationExtention.reset();
		}

		m_applicationExtention.reset();
		m_time.reset();
		m_jobSystem.reset();
		m_level.reset();
		m_window.reset();
		m_assetManager->FlushCompletely();
		m_graphicsSystem.reset();
		m_assetManager.reset();
	}
}
