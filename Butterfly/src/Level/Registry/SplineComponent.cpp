#include "Level/Registry/SplineComponent.hpp"
#include "Level/Registry/TransformComponent.hpp"

namespace Butterfly
{
	SplineComponent::SplineComponent(Entity entity)
		: m_entity(entity)
	{
	}

	void SplineComponent::SetRotatePoints(const std::vector<glm::quat>& points)
	{
		m_rotatePoints = points;
	}

	const std::vector<glm::quat>& SplineComponent::GetRotatePoints() const
	{
		return m_rotatePoints;
	}

	uint32_t SplineComponent::NumSegments() const
	{
		return m_spline.NumSegments();
	}

	glm::vec3 SplineComponent::GetLocalSegmentPositionAlongSpline(uint32_t segmentIndex, float t) const
	{
		return m_spline.GetSplinePositionFromSegment(segmentIndex, t);
	}

	glm::vec3 SplineComponent::GetLocalPositionAlongSpline(float t) const
	{
		return m_spline.GetSplinePosition(t);
	}

	glm::vec3 SplineComponent::GetWorldSegmentPositionAlongSpline(uint32_t segmentIndex, float t) const
	{
		Entity entity(m_entity);
		const glm::mat4 worldMatrix = entity.GetComponent<TransformComponent>().GetWorldMatrix();
		return worldMatrix * glm::vec4(m_spline.GetSplinePositionFromSegment(segmentIndex, t), 1.0f);
	}

	glm::vec3 SplineComponent::GetWorldPositionAlongSpline(float t) const
	{
		Entity entity(m_entity);
		const glm::mat4 worldMatrix = entity.GetComponent<TransformComponent>().GetWorldMatrix();
		return worldMatrix * glm::vec4(m_spline.GetSplinePosition(t), 1.0f);
	}

	const CubicSpline& SplineComponent::GetSpline() const
	{
		return m_spline;
	}

	void SplineComponent::SetPoints(const std::vector<glm::vec3>& points)
	{
		m_spline.SetPoints(points);
	}

	const std::vector<glm::vec3>& SplineComponent::GetPoints() const
	{
		return m_spline.GetPoints();
	}
}
