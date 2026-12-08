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
	class D3D12GraphicsContext;
	class D3D12Device;
	class D3D12ShaderCompiler;
	class SharedRenderResources;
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
		Window& GetWindow() { return *m_window; }
		D3D12GraphicsContext& GetGraphicsContext() const { return *m_graphicsContext; }
		Renderer& GetRenderer() const { return *m_renderer; }
		D3D12Device& GetDevice() const { return *m_device; }
		SharedRenderResources& GetSharedRenderResources() const { return *m_sharedRenderResources; }
		D3D12ShaderCompiler& GetShaderCompiler() const { return *m_shaderCompiler; }

		void SetApplicationExtention(IApplicationExtention* extention) { m_applicationExtention.reset(extention); }

	private:
		inline static Application* s_instance;
		bool m_running = true;
		
		ScopePtr<Window> m_window;
		ScopePtr<D3D12ShaderCompiler> m_shaderCompiler;
		ScopePtr<D3D12Device> m_device;
		ScopePtr<D3D12GraphicsContext> m_graphicsContext;
		ScopePtr<Renderer> m_renderer;
		ScopePtr<SharedRenderResources> m_sharedRenderResources;
		ScopePtr<AssetManager> m_assetManager;
		ScopePtr<LevelManager> m_level;
		ScopePtr<JobSystem> m_jobSystem;
		ScopePtr<Time> m_time;
		ScopePtr<IApplicationExtention> m_applicationExtention;
	};
}
