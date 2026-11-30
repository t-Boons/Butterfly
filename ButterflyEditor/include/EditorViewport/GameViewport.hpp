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

		virtual void OnTick() override;

		virtual void OnPreRender() override;

		virtual CameraData GetCamera() const
		{
			glm::mat4 viewProjection = glm::mat4(0.0f);
			glm::mat4 view = glm::mat4(1.0f);
			glm::mat4 projection = glm::mat4(1.0f);
			glm::vec3 cameraPosition = glm::vec3(0.0f);
			float zNear = 0.0f, zFar = 0.0f;
			bool cameraFound = false;
			for (const auto &[entity, camera, transform] : Application::Get().GetLevel().GetEntityRegistry().view<CameraComponent, TransformComponent>().each())
			{
				if (camera.GetCameraIndex() == m_mainCameraIndex)
				{
					cameraFound = true;
					cameraPosition = transform.GetPosition();
					view = camera.GetViewMatrix(transform.GetPosition(), transform.GetRotation());
					viewProjection = camera.GetViewprojectionMatrrix(transform.GetPosition(), transform.GetRotation());
					projection = camera.GetProjectionMatrix();
					zNear = camera.GetZNear();
					zFar = camera.GetZFar();
					break;
				}
			}

			CameraData cameraData;
			cameraData.ViewProjection = viewProjection;
			cameraData.CameraPosition = cameraPosition;
			cameraData.InverseView = glm::transpose(glm::inverse(view));
			cameraData.InverseProjection = glm::transpose(glm::inverse(projection));
			cameraData.Near = zNear;
			cameraData.Far = zFar;
			return cameraData;
		}

		virtual const IScene* GetScene() const { return nullptr; }
        virtual RenderSettings GetSettings() const { return RenderSettings{}; }


		virtual glm::ivec2 GetViewportSize() const { return glm::ivec2(100); }

		virtual void OnResize(const glm::ivec2 &size)
		{
			for (const auto &[entity, camera, transform] : Application::Get().GetLevel().GetEntityRegistry().view<CameraComponent, TransformComponent>().each())
			{
				camera.SetAspectRatio(static_cast<float>(size.x) / static_cast<float>(size.y));
			}
		}

		virtual std::string GetName() const { return "Game Viewport"; }
		virtual void OnPostRender() {}
		virtual void OnRender() {}

		virtual void OnImGuiUpdate() = 0;

	private:
		uint32_t m_mainCameraIndex = 0;
		bool m_oldCameraFound = false;
		bool m_shouldUpdateRenderPipeline = true;
	};
}