#pragma once
#include "Butterfly.hpp"
#include "EditorViewport/SpectatorCamera.hpp"
#include "EditorViewport/EditorViewportExtention.hpp"
#include "ImGuizmo/ImGuizmo.h"

namespace Butterfly
{

	class LevelViewport : public IEditorViewportExtention, public IViewportClient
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

		virtual CameraData GetCamera() const
		{
			CameraData cameraData;
			cameraData.ViewProjection = m_spectatorCam.GetCamera()->ViewProjectionMatrix();
			cameraData.CameraPosition = m_spectatorCam.GetCamera()->Position();
			cameraData.InverseView = glm::transpose(glm::inverse(m_spectatorCam.GetCamera()->ViewMatrix()));
			cameraData.InverseProjection = glm::transpose(glm::inverse(m_spectatorCam.GetCamera()->ProjectionMatrix()));
			cameraData.Near = m_spectatorCam.GetCamera()->Near();
			cameraData.Far = m_spectatorCam.GetCamera()->Far();
			return cameraData;
		}

		virtual RenderSettings GetSettings() const {return RenderSettings{}; }
		virtual glm::ivec2 GetViewportSize() const {return m_viewportSize; }
		virtual std::string GetName() const { return "Editor Viewport"; };

		virtual void OnResize(const glm::ivec2& size) override;

		virtual void OnPreRender() override;
		virtual void OnPostRender() override;
		virtual void OnTick() override;
		virtual void OnRenderImGUI() override;

		virtual void OnImGuiUpdate() override {}
		virtual void OnRender() override {}
		

		void RenderObjectPicker(const ViewportRenderEvent &event);

	private:
		void RenderGrid();
		void RenderObjectHelpersImGui();
		void RenderObjectBoundingBoxes();

		glm::ivec2 m_viewportSize = {100, 100};

		SpectatorCamera m_spectatorCam;


		ObjectMovementSpace m_objectMovementSpace = ObjectMovementSpace::World;
		ImGuizmo::OPERATION m_currentOperation = ImGuizmo::OPERATION::TRANSLATE;
		EventReceiver<Level *> m_levelChangedReceiver;

		bool m_boundingBoxesVisible = true;
		bool m_gridVisible = true;
		bool m_gizmosVisible = true;
	};
}
