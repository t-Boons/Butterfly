#include "Renderer/ForwardRenderer.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/View.hpp"
#include "Renderer/Scene.hpp"
#include "Renderer/Graph/GraphBuilder.hpp"

namespace Butterfly
{
	ForwardRenderer::ForwardRenderer()
	{
		BF_CORE_LOG_INFO("Initializing ForwardRenderer");
	}

	void ForwardRenderer::RegisterRendererExtention(IRendererExtention* extention)
	{
		if (std::find(m_rendererExtentions.begin(), m_rendererExtentions.end(), extention) == m_rendererExtentions.end())
		{
			m_rendererExtentions.push_back(extention);
		}
	}

	void ForwardRenderer::UnRegisterRendererExtention(IRendererExtention* extention)
	{
		m_rendererExtentions.erase(std::remove(m_rendererExtentions.begin(), m_rendererExtentions.end(), extention), m_rendererExtentions.end());
	}

	void ForwardRenderer::RegisterScene(const IScene* scene)
	{
		if (m_sceneData.find(scene) == m_sceneData.end())
		{
			m_sceneData[scene] = MakeScope<SceneData>();
		}
	}

	void ForwardRenderer::UnRegisterScene(const IScene* scene)
	{
		m_sceneData.erase(scene);
	}

	void ForwardRenderer::RegisterViewport(IViewportClient *client)
	{
		if (m_viewData.find(client) == m_viewData.end())
		{
			m_viewData[client] = MakeScope<ViewData>();
		}
	}

	void ForwardRenderer::UnRegisterViewport(IViewportClient *client)
	{
		m_viewData.erase(client);
	}

	ViewData *ForwardRenderer::GetViewportDateTemporary(IViewportClient *client)
	{
		if (m_viewData.find(client) != m_viewData.end())
		{
			return m_viewData[client].get();
		}
		return nullptr;
	}

	void ForwardRenderer::Render(GraphBuilder& builder, uint32_t frameIndex, uint64_t fenceValue)
	{
		// Update all scenes and viewports for the current frame.
		for (auto &[scene, data] : m_sceneData)
		{
			UpdateScene(scene, *data, frameIndex, builder);
		}

		for (auto &[scene, data] : m_sceneData)
		{
			for (auto &[viewClient, viewData] : m_viewData)
			{
				if(scene == viewClient->GetScene())
				{
					UpdateViewport(viewClient, *viewData, *data, frameIndex, fenceValue);
				}
			}
		}

		// Call OnPreRender for all registered renderer extentions for each viewport.
		for (auto &[client, data] : m_viewData)
		{
			for(auto& extention : m_rendererExtentions)
			{
				ViewRenderContext context{*client, *m_sceneData[client->GetScene()], *data};
				extention->OnPreRender(context);
			}
		}

		for (auto &[scene, data] : m_sceneData)
		{
			builder.BeginGPUMarker("Render Scene: " + scene->GetName());
			RenderScene(builder, *data);
			builder.EndGPUMarker();

			for (auto &[viewClient, viewData] : m_viewData)
			{
				if (viewClient->GetScene() != scene)
				{
					continue;
				}

				builder.BeginGPUMarker("View: " + viewClient->GetName());

				SceneData &sceneData = *m_sceneData[viewClient->GetScene()];
				RenderViewport(builder, *viewClient, sceneData, *viewData);

				for (auto &extention : m_rendererExtentions)
				{
					ViewRenderContext context{*viewClient, sceneData, *viewData};
					extention->OnRender(builder, context);
				}

				builder.AddPass("Prepare View Color for Sampling", [colorTarget = viewData->ColorTarget.get()](D3D12CommandList& list)
				{
					colorTarget->GetResource().TransitionAll(list, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
				});

				builder.EndGPUMarker();
			}
		}
	}

	ForwardRenderer::~ForwardRenderer()
	{
		BF_CORE_LOG_INFO("Shutting down ForwardRenderer");

		m_sceneData.clear();
		m_viewData.clear();
		
		m_rendererExtentions.clear();
		m_viewData.clear();
		m_sceneData.clear();
	}
}
