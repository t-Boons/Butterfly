#pragma once
#include "Butterfly.hpp"
#include "EditorViewport/SpectatorCamera.hpp"
#include "EditorViewport/EditorViewportExtention.hpp"

namespace Butterfly
{
	class GameViewport : public IEditorViewportExtention, public IViewportClient
	{
	public:
		GameViewport();
		~GameViewport();

		virtual void OnTick()
		{
			m_hasCamera = false;
			for (const auto &[entity, camera, transform] : Application::Get().GetLevel().GetEntityRegistry().view<CameraComponent, TransformComponent>().each())
			{
					camera.SetAspectRatio(static_cast<float>(m_viewportSize.x) / static_cast<float>(m_viewportSize.y));

				if (camera.GetCameraIndex() == m_mainCameraIndex)
				{
					m_hasCamera = true;
					m_cameraData.CameraPosition = transform.GetPosition();
					m_cameraData.InverseView = glm::transpose(glm::inverse(camera.GetViewMatrix(transform.GetPosition(), transform.GetRotation())));
					m_cameraData.ViewProjection = camera.GetViewprojectionMatrrix(transform.GetPosition(), transform.GetRotation());
					m_cameraData.InverseProjection = glm::transpose(glm::inverse(camera.GetProjectionMatrix()));
					m_cameraData.Near = camera.GetZNear();
					m_cameraData.Far = camera.GetZFar();
				}
			}
		}

		virtual void OnRenderImGUI() override;
		
		virtual std::string GetName() const { return "Game Viewport"; }
		virtual glm::ivec2 GetViewportSize() const { return m_viewportSize; }
		virtual CameraData GetCamera() const { return m_cameraData; }
		virtual const IScene* GetScene() const { return Application::Get().GetLevel().GetActiveLevel().m_scene.get(); }
        virtual RenderSettings GetSettings() const
		{
			RenderSettings settings;
			settings.ShouldBeRendered = m_hasCamera;
			return settings;
		}

		virtual void OnResize(const glm::ivec2 &size) override
		{
			for (const auto &[entity, camera, transform] : Application::Get().GetLevel().GetEntityRegistry().view<CameraComponent, TransformComponent>().each())
			{
				camera.SetAspectRatio(static_cast<float>(size.x) / static_cast<float>(size.y));
			}
		}


	private:
		glm::ivec2 m_viewportSize = {1, 1};

		uint32_t m_mainCameraIndex = 0;
		bool m_hasCamera = false;
		CameraData m_cameraData;
	};
}