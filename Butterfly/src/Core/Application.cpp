#include "Core/Application.hpp"
#include "Core/JobSystem.hpp"
#include "Core/Time.hpp"
#include "Level/Level.hpp"
#include "Asset/AssetManager.hpp"
#include "Core/Window.hpp"
#include "Renderer/D3D12/D3D12Context.hpp"
#include "Renderer/D3D12/D3D12Device.hpp"
#include "Renderer/D3D12/D3D12ShaderCompiler.hpp"
#include "Renderer/Renderer.hpp"
#include "Renderer/SharedRenderResources.hpp"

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

		BF_CORE_LOG_INFO("Initializing Graphics");
#ifdef BUTTERFLY_DEBUG
		constexpr bool useGraphicsDebugLayer = true;
#else
		constexpr bool useGraphicsDebugLayer = false;
#endif
		m_shaderCompiler = MakeScope<D3D12ShaderCompiler>();
		m_device = MakeScope<D3D12Device>(useGraphicsDebugLayer);
		m_graphicsContext = MakeScope<D3D12GraphicsContext>(*m_device, *m_window);
		m_renderer = MakeScope<Renderer>(*m_device);
		m_sharedRenderResources = MakeScope<SharedRenderResources>(*m_device);
		BF_CORE_LOG_INFO("Graphics initialized");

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
		m_renderer->Render();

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

		m_time.reset();
		m_jobSystem.reset();
		m_level.reset();
		m_assetManager->FlushCompletely();
		m_assetManager.reset();
		m_sharedRenderResources.reset();
		m_renderer.reset();
		m_graphicsContext.reset();
		m_window.reset();
		m_shaderCompiler.reset();
		m_device.reset();
	}
}
