#include "Renderer/DebugRenderer.hpp"

namespace Butterfly
{
	void DebugRenderer::DrawLine(const glm::vec3& start, const glm::vec3& end, const glm::vec4& color)
	{
		m_debugVertices.push_back({ start, color });
		m_debugVertices.push_back({ end, color });
	}

	void DebugRenderer::DrawBox(const glm::vec3& min, const glm::vec3& max, const glm::vec4& color)
	{
		DrawLine({ min.x, min.y, min.z }, { max.x, min.y, min.z }, color);
		DrawLine({ min.x, max.y, min.z }, { max.x, max.y, min.z }, color);
		DrawLine({ min.x, min.y, max.z }, { max.x, min.y, max.z }, color);
		DrawLine({ min.x, max.y, max.z }, { max.x, max.y, max.z }, color);

		DrawLine({ min.x, min.y, min.z }, { min.x, max.y, min.z }, color);
		DrawLine({ max.x, min.y, min.z }, { max.x, max.y, min.z }, color);
		DrawLine({ min.x, min.y, max.z }, { min.x, max.y, max.z }, color);
		DrawLine({ max.x, min.y, max.z }, { max.x, max.y, max.z }, color);

		DrawLine({ min.x, min.y, min.z }, { min.x, min.y, max.z }, color);
		DrawLine({ max.x, min.y, min.z }, { max.x, min.y, max.z }, color);
		DrawLine({ min.x, max.y, min.z }, { min.x, max.y, max.z }, color);
		DrawLine({ max.x, max.y, min.z }, { max.x, max.y, max.z }, color);
	}

	void DebugRenderer::DrawSphere(const glm::vec3& center, float radius, const glm::vec4& color)
	{
		for (int i = 0; i < 360; i += 360 / NUM_CIRCLE_VERTICES)
		{
			float rad = glm::radians((float)i);
			float nextRad = glm::radians((float)(i + 360 / NUM_CIRCLE_VERTICES));
			glm::vec3 p1 = center + glm::vec3(radius * cos(rad), radius * sin(rad), 0.0f);
			glm::vec3 p2 = center + glm::vec3(radius * cos(nextRad), radius * sin(nextRad), 0.0f);
			DrawLine(p1, p2, color);
			p1 = center + glm::vec3(0.0f, radius * cos(rad), radius * sin(rad));
			p2 = center + glm::vec3(0.0f, radius * cos(nextRad), radius * sin(nextRad));
			DrawLine(p1, p2, color);
			p1 = center + glm::vec3(radius * cos(rad), 0.0f, radius * sin(rad));
			p2 = center + glm::vec3(radius * cos(nextRad), 0.0f, radius * sin(nextRad));
			DrawLine(p1, p2, color);
		}
	}


	void DebugRenderer::DrawCircle(const glm::vec3& center, float radius, const glm::vec4& color)
	{
		for (int i = 0; i < 360; i += 360 / NUM_CIRCLE_VERTICES)
		{
			float rad = glm::radians((float)i);
			float nextRad = glm::radians((float)(i + 360 / NUM_CIRCLE_VERTICES));
			glm::vec3 p1 = center + glm::vec3(radius * cos(rad), radius * sin(rad), 0.0f);
			glm::vec3 p2 = center + glm::vec3(radius * cos(nextRad), radius * sin(nextRad), 0.0f);
			DrawLine(p1, p2, color);
		}
	}

	void DebugRenderer::DrawFrustum(const glm::mat4& projection, const glm::vec4& color)
	{
		const glm::vec4 clipCorners[8] =
		{
			// Near
			{ -1.0f, -1.0f, 0.0f, 1.0f },
			{  1.0f, -1.0f, 0.0f, 1.0f },
			{  1.0f,  1.0f, 0.0f, 1.0f },
			{ -1.0f,  1.0f, 0.0f, 1.0f },

			// Far
			{ -1.0f, -1.0f, 1.0f, 1.0f },
			{  1.0f, -1.0f, 1.0f, 1.0f },
			{  1.0f,  1.0f, 1.0f, 1.0f },
			{ -1.0f,  1.0f, 1.0f, 1.0f }
		};

		glm::vec3 corners[8];
		const glm::mat4 invProjection = glm::inverse(projection);

		for (int i = 0; i < 8; ++i)
		{
			glm::vec4 corner = invProjection * clipCorners[i];
			corners[i] = glm::vec3(corner) / corner.w;
		}
		// Near plane.
		DrawLine(corners[0], corners[1], color);
		DrawLine(corners[1], corners[2], color);
		DrawLine(corners[2], corners[3], color);
		DrawLine(corners[3], corners[0], color);

		// Far plane.
		DrawLine(corners[4], corners[5], color);
		DrawLine(corners[5], corners[6], color);
		DrawLine(corners[6], corners[7], color);
		DrawLine(corners[7], corners[4], color);

		// Connect Near and Far.
		DrawLine(corners[0], corners[4], color);
		DrawLine(corners[1], corners[5], color);
		DrawLine(corners[2], corners[6], color);
		DrawLine(corners[3], corners[7], color);
	}
}
