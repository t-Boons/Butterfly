#pragma once
#include "Core/Common.hpp"


namespace Butterfly
{
	struct SceneData;
	struct ViewData;
	class IScene;
	class IViewportClient;
	class GraphBuilder;
	class D3D12Device;
	class DebugRenderer;
	struct RenderSettings;
	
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

	class ForwardRenderer : public NonCopyable
	{
	public:
		ForwardRenderer();
		~ForwardRenderer();

		void Render(GraphBuilder& builder, uint32_t frameIndex, uint64_t fenceValue);

		void RegisterRendererExtention(IRendererExtention* extention);
		void UnRegisterRendererExtention(IRendererExtention* extention);
		void RegisterScene(const IScene* scene);
		void UnRegisterScene(const IScene* scene);
		void RegisterViewport(IViewportClient* client);
		void UnRegisterViewport(IViewportClient* client);
		ViewData* GetViewportDateTemporary(IViewportClient* client);

	private:
		std::unordered_map<const IScene*, ScopePtr<SceneData>> m_sceneData;
		std::unordered_map<IViewportClient*, ScopePtr<ViewData>> m_viewData;
		std::vector<IRendererExtention*> m_rendererExtentions;

	};
}
