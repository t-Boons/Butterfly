#pragma once
#include "Core/Common.hpp"
#include "Core/EventDispatcher.hpp"
#include "Core/WindowEvents.hpp"


namespace Butterfly
{
	class SceneData;
	class ViewData;
	class IScene;
	class IViewportClient;
	class GraphBuilder;
	class ImGUIRenderer;
	class DebugRenderer;
	class GraphicsSystem;
	class Texture;
	class D3D12CommandList;
	class D3D12Device;
	
	struct ViewRenderContext
	{
		IViewportClient& client;
		const SceneData& SceneData;
		const ViewData& ViewData;
	};

	class IRendererExtention
	{
	public:
		virtual void OnPreRender(ViewRenderContext& context) {}
		virtual void OnRender(GraphBuilder& builder, ViewRenderContext& context) {}
	};

	class Renderer : public NonCopyable
	{
	public:
		Renderer(D3D12Device& device, GraphicsSystem& graphicsSystem);
		~Renderer();

		void Render();

		void RegisterRendererExtention(IRendererExtention* extention);
		void UnRegisterRendererExtention(IRendererExtention* extention);
		void RegisterScene(const IScene* scene);
		void UnRegisterScene(const IScene* scene);
		void RegisterViewport(IViewportClient* client);
		void UnRegisterViewport(IViewportClient* client);
		ViewData* GetViewportDateTemporary(IViewportClient* client);

		ImGUIRenderer& GetImGUIRenderer() const { return *m_imGUIRenderer; }
		DebugRenderer& GetDebugRenderer() const { return *m_debugRenderer; }

		bool IsRecordingCommandList() const { return m_isRecording; }

	private:
		uint32_t m_frameIndex = 0;

		GraphicsSystem& m_graphicsSystem;
		D3D12Device& m_device;

		EventReceiver<WindowResizeEvent> m_windowResizeReceiver;
		EventReceiver<> m_windowRefreshReceiver;

		ScopePtr<Texture> m_outputTexture;

		std::unordered_map<const IScene*, ScopePtr<SceneData>> m_sceneData;
		std::unordered_map<IViewportClient*, ScopePtr<ViewData>> m_viewData;
		std::vector<IRendererExtention*> m_rendererExtentions;

		PerFrame<uint32_t> m_fenceValues;
		PerFrame<ScopePtr<D3D12CommandList>> m_cmdList;
		ScopePtr<ImGUIRenderer> m_imGUIRenderer;
		ScopePtr<DebugRenderer> m_debugRenderer;
		bool m_isRecording = false;
	};
}