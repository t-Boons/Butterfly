#pragma once
#include "Common.hpp"

namespace Butterfly
{
	class Window;
	class Renderer;
	class Time;
	class LevelManager;
	class JobSystem;
	class AssetManager;
	class Input;
	class GraphicsSystem;

	class D3D12CommandList;
	class IApplicationExtention : public NonCopyableNonMoveable
	{
	public:
		virtual void OnInit() {}
		virtual void OnTick() {}
		virtual void OnShutdown() {}
	};

	class Application : public NonCopyableNonMoveable
	{
	public:
		Application();
		~Application();

		void Init();
		void Tick();
		void Quit();

		static Application& Get() { return *s_instance; }
		Time& GetTime() { return *m_time; }
		LevelManager& GetLevel() { return *m_level; }
		JobSystem& GetJobSystem() { return *m_jobSystem; }
		AssetManager& GetAssetManager() { return *m_assetManager; }
		GraphicsSystem& GetGraphicsSystem() { return *m_graphicsSystem; }
		Window& GetWindow() { return *m_window; }

		void SetApplicationExtention(IApplicationExtention* extention) { m_applicationExtention.reset(extention); }

	private:
		inline static Application* s_instance;
		bool m_running = true;
		
		ScopePtr<IApplicationExtention> m_applicationExtention;

		ScopePtr<GraphicsSystem> m_graphicsSystem;
		ScopePtr<Window> m_window;
		ScopePtr<Time> m_time;
		ScopePtr<LevelManager> m_level;
		ScopePtr<JobSystem> m_jobSystem;
		ScopePtr<AssetManager> m_assetManager;
	};
}
