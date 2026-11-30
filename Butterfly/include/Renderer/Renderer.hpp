#pragma once
#include "Core/Common.hpp"
#include "Core/EventDispatcher.hpp"
#include "Core/Window.hpp"
#include "Renderer/RenderIncludes.hpp"
#include "Renderer/Material.hpp"

#include "Asset/AssetTypes.hpp"
#include "Renderer/ShadowMap.hpp"

#include "Renderer/GPUStructs.hpp"

namespace Butterfly
{
	class GraphTransientResourceCache;
	class RenderPipeline;
	class SharedRenderResources;

	class SceneData;
	class ViewData;
	class IScene;
	class IViewportClient;

	class Renderer : public NonCopyable
	{
	public:
		Renderer();
		~Renderer();

		void Render();

		void RegisterScene(const IScene* scene);
		void UnRegisterScene(const IScene* scene);
		void RegisterViewport(IViewportClient* client);
		void UnRegisterViewport(IViewportClient* client);
		ViewData* GetViewportDateTemporary(IViewportClient* client);

		const SharedRenderResources& GetSharedRenderResources() const { return *m_sharedRenderResources; }
		
		EventDispatcher<> ImGuiRender;

	private:
		uint32_t m_frameIndex = 0;
		uint32_t m_previousFrame = 0;

		EventReceiver<WindowResizeEvent> m_windowResizeReceiver;
		EventReceiver<> m_windowRefreshReceiver;

		RefPtr<SharedRenderResources> m_sharedRenderResources;

		RefPtr<Texture> m_outputTexture;

		std::unordered_map<const IScene*, RefPtr<SceneData>> m_sceneData;
		std::unordered_map<IViewportClient*, RefPtr<ViewData>> m_viewData;

		PerFrame<RefPtr<D3D12Fence>> m_fences;
		PerFrame<RefPtr<D3D12CommandList>> m_cmdList;
	};
}