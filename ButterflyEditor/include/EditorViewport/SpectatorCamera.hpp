#pragma once
#include "Butterfly.hpp"

namespace Butterfly
{
	class SpectatorCamera
	{
	public:
		SpectatorCamera(float speed = 15.0f, float sensitivity = 1.25f, ScopePtr<Camera> camera = MakeScope<Camera>())
			: m_camera(std::move(camera)), m_speed(speed), m_sensitivity(sensitivity), m_MouseDelta({ 0,0 })
		{}

		void Tick(const Input& input, float deltaTime);

		Camera& GetCamera() const { return *m_camera; }

	private:
		ScopePtr<Camera> m_camera;
		glm::vec2 m_MouseDelta;
		float m_speed;
		float m_sensitivity;
	};
}