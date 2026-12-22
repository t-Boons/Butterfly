#pragma once
#include "Core/Common.hpp"
#include <chrono>

namespace Butterfly
{
	class Time : public NonCopyable
	{
	public:
		Time();
		~Time();

		void Tick();
		double GetElapsed() const { return m_elapsedTime; }
		float GetElapsedFloat() const { return static_cast<float>(m_elapsedTime); }
		float GetDeltaTime() const { return m_deltaTime; }

	private:
		std::chrono::steady_clock::time_point m_startTime;
		std::chrono::steady_clock::time_point m_lastTime;

		float m_deltaTime;
		double m_elapsedTime;
	};
}