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
	class StagingBuffer;
	class SceneData;
	class ViewData;
	class DebugRenderer;
	class IScene;
	class IViewportClient;
	class D3D12Resource;

	class StagingTextureBuffer;
	class StagingBuffer;
	struct StagingBufferDesc;
	struct StagingTextureBufferDesc;

	class StructuredBuffer;
	class Texture;

	class ImGUIRenderer;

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
		Renderer();
		~Renderer();

		void Render();

		void RegisterRendererExtention(IRendererExtention* extention);
		void UnRegisterRendererExtention(IRendererExtention* extention);
		void RegisterScene(const IScene* scene);
		void UnRegisterScene(const IScene* scene);
		void RegisterViewport(IViewportClient* client);
		void UnRegisterViewport(IViewportClient* client);
		ViewData* GetViewportDateTemporary(IViewportClient* client);
		
		const SharedRenderResources& GetSharedRenderResources() const { return *m_sharedRenderResources; }

		ImGUIRenderer& GetImGUIRenderer() const { return *m_imGUIRenderer; }
		DebugRenderer& GetDebugRenderer() const { return *m_debugRenderer; }

		bool IsRecordingCommandList() const { return m_isRecording; }

	private:
		uint32_t m_frameIndex = 0;

		EventReceiver<WindowResizeEvent> m_windowResizeReceiver;
		EventReceiver<> m_windowRefreshReceiver;

		RefPtr<SharedRenderResources> m_sharedRenderResources;

		RefPtr<Texture> m_outputTexture;

		std::unordered_map<const IScene*, RefPtr<SceneData>> m_sceneData;
		std::unordered_map<IViewportClient*, RefPtr<ViewData>> m_viewData;
		std::vector<IRendererExtention*> m_rendererExtentions;

		PerFrame<uint32_t> m_fenceValues;
		PerFrame<RefPtr<D3D12CommandList>> m_cmdList;
		RefPtr<ImGUIRenderer> m_imGUIRenderer;
		RefPtr<DebugRenderer> m_debugRenderer;
		bool m_isRecording = false;
	};
}