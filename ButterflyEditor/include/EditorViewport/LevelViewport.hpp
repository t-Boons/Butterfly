#pragma once
#include "Butterfly.hpp"
#include "EditorViewport/SpectatorCamera.hpp"
#include "EditorViewport/EditorViewportExtention.hpp"
#include "ImGuizmo/ImGuizmo.h"

namespace Butterfly
{

	class LevelViewport : public IEditorViewportExtention, public IViewportClient, public IRendererExtention
	{
	public:
		enum class ObjectMovementSpace
		{
			World,
			Local
		};

		LevelViewport();
		~LevelViewport();

		virtual const IScene* GetScene() const
		{
			return Application::Get().GetLevel().GetActiveLevel().m_scene.get();
		}

		virtual CameraData GetCamera() const { return m_cameraData; }
		virtual RenderSettings GetSettings() const
		{
			RenderSettings settings;
			settings.ShouldBeRendered = true;
			settings.ColorSpace = ColorSpace::SRGB;
			settings.DrawDebugLines = m_drawDebugLines;
			return settings;
		}

		virtual glm::ivec2 GetViewportSize() const {return m_viewportSize; }
		virtual std::string GetName() const { return "Editor Viewport"; };

		virtual void OnResize(const glm::ivec2& size) override;
		virtual void OnTick() override;

		virtual void OnRenderImGUI() override;

		virtual void OnRender(GraphBuilder& builder, ViewRenderContext& context) override;

	private:
		void RenderGrid();
		void RenderObjectHelpersImGui();
		void RenderObjectBoundingBoxes();
		void RenderReflectionProbeBoxes();

		glm::ivec2 m_viewportSize = {0, 0};

		SpectatorCamera m_spectatorCam;
		CameraData m_cameraData;

		ObjectMovementSpace m_objectMovementSpace = ObjectMovementSpace::World;
		ImGuizmo::OPERATION m_currentOperation = ImGuizmo::OPERATION::TRANSLATE;
		EventReceiver<Level*> m_levelChangedReceiver;

		bool m_boundingBoxesVisible = true;
		bool m_gridVisible = true;
		bool m_gizmosVisible = true;
		bool m_drawDebugLines = true;

		ScopePtr<TextureReadback> m_objectPickerReadback;
	};
}
