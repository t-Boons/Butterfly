#pragma once
#include "Core/Common.hpp"

#define NUM_DEBUG_VERTICES 4096 * 2
#define NUM_CIRCLE_VERTICES 20

namespace Butterfly
{
	class DebugRenderer
	{
	public:
		struct DebugLine
		{
			glm::vec3 Position;
			glm::vec4 Color;
		};

		void DrawLine(const glm::vec3& start, const glm::vec3& end, const glm::vec4& color);
		void DrawBox(const glm::vec3& min, const glm::vec3& max, const glm::vec4& color);
		void DrawSphere(const glm::vec3& center, float radius, const glm::vec4& color);
		void DrawCircle(const glm::vec3& center, float radius, const glm::vec4& color);
		void DrawFrustum(const glm::mat4& projection, const glm::vec4& color);

        const std::vector<DebugLine>& GetDebugDrawVertices() { return m_debugVertices; }
        void ClearDebugDrawVertices() { m_debugVertices.clear(); }
		
	private:
		std::vector<DebugLine> m_debugVertices;
	};
}
