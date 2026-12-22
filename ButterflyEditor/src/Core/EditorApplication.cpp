#include "Core/EditorApplication.hpp"
#include "EditorCache/EditorCache.hpp"
#include "EditorViewport/EditorViewport.hpp"

namespace Butterfly
{
	void EditorApplication::OnInit()
	{
		BF_PROFILE_EVENT()

		s_instance = this;

		m_editorCache = new EditorCache();
		m_editorViewport = new EditorViewport();
	}

	void EditorApplication::OnTick()
	{
		BF_PROFILE_EVENT()

		m_editorViewport->Tick();


		Entity spline;	
		Entity camera;
		camera = Application::Get().GetLevel().GetActiveLevel().FindEntityByName("Camera");
		spline = Application::Get().GetLevel().GetActiveLevel().FindEntityByName("Spline");

		SplineComponent* splineComponent = spline ? spline.TryGetComponent<SplineComponent>() : nullptr;
		TransformComponent* cameraTransform = camera ? camera.TryGetComponent<TransformComponent>() : nullptr;

		static float t = 0;	
		if(splineComponent && cameraTransform)
		{
			t += Application::Get().GetTime().GetDeltaTime() * 0.025f;
			t = fmod(t, 1.0f);
			const glm::vec3 position = splineComponent->GetWorldPositionAlongSpline(t);
			cameraTransform->SetPosition(position);
		}
	}

	void EditorApplication::OnShutdown()
	{
		BF_PROFILE_EVENT()

		delete m_editorCache;
		delete m_editorViewport;
	}
}
