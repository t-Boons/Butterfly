#pragma once
#include "Core/Common.hpp"
#include "Level/Entity.hpp"
#include "Math/Spline.hpp"

namespace Butterfly
{
	class TransformComponent;

	struct SplineComponent
	{
		SplineComponent(Entity entity);

		void SetRotatePoints(const std::vector<glm::quat>& points);
		const std::vector<glm::quat>& GetRotatePoints() const;

		uint32_t NumSegments() const;
		glm::vec3 GetLocalSegmentPositionAlongSpline(uint32_t segmentIndex, float t) const;
		glm::vec3 GetLocalPositionAlongSpline(float t) const;

		glm::vec3 GetWorldSegmentPositionAlongSpline(uint32_t segmentIndex, float t) const;
		glm::vec3 GetWorldPositionAlongSpline(float t) const;

		const CubicSpline& GetSpline() const;

	private:
		void SetPoints(const std::vector<glm::vec3>& points);
		const std::vector<glm::vec3>& GetPoints() const;

		friend class ComponentRegistry;

		Entity m_entity;
		CubicSpline m_spline;
		std::vector<glm::quat> m_rotatePoints;
	};
}
