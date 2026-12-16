#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
    class CubicSpline
    {
    public:
        CubicSpline()
        {
        }

        void SetPoints(const std::vector<glm::vec3>& points)
        {
            m_controlPoints = points;
            ControlPointsChanged();
        }

        const std::vector<glm::vec3>& GetPoints() const
        {
            return m_controlPoints;
        }

        uint32_t NumSegments() const
        {
            return static_cast<int>(m_controlPoints.size() > 1 ? m_controlPoints.size() - 1 : 0);
        }

        glm::vec3 GetSplinePosition(float T) const
        {
            const int n = static_cast<int>(m_controlPoints.size());
            if (n == 0) return glm::vec3(0.0f);
            if (n == 1) return m_controlPoints[0];

            T = glm::clamp(T, 0.0f, 1.0f);

            float f = T * (n - 1);
            int   i = std::min((int)f, n - 2);
            float t = f - i;
            float u = 1.0f - t;

            return EvaluateSpline(i, t);
        }

        glm::vec3 GetSplinePositionFromSegment(int segmentIndex, float t) const
        {
            const int n = static_cast<int>(m_controlPoints.size());
            if (n == 0) return glm::vec3(0.0f);
            if (n == 1) return m_controlPoints[0];

            segmentIndex = glm::clamp(segmentIndex, 0, n - 2);
            t = glm::clamp(t, 0.0f, 1.0f);

            return EvaluateSpline(segmentIndex, t);
        }

    private:
        void ControlPointsChanged()
        {
            EvaluateSplineM();
        }

        glm::vec3 EvaluateSpline(int i, float t) const
        {
            float u = 1.0f - t;
            return u * m_controlPoints[i] + t * m_controlPoints[i + 1] + ((u * u * u - u) * m_splineM[i] + (t * t * t - t) * m_splineM[i + 1]) / 6.0f;
        }

        void EvaluateSplineM()
        {
            const int n = static_cast<int>(m_controlPoints.size());
            std::vector<glm::vec3> M(n, glm::vec3(0));
            std::vector<glm::vec3> d(n, glm::vec3(0));
            std::vector<float>  c(n, 0.0f);
            for (int i = 1; i < n - 1; i++)
            {
                float m = 4.0f - c[i - 1];
                c[i] = 1.0f / m;
                d[i] = (6.0f * (m_controlPoints[i + 1] - 2.0f * m_controlPoints[i] + m_controlPoints[i - 1]) - d[i - 1]) / m;
            }

            for (int i = n - 2; i > 0; i--)
                M[i] = d[i] - c[i] * M[i + 1];

            m_splineM = M;
        }

        std::vector<glm::vec3> m_controlPoints;
        std::vector<glm::vec3> m_splineM;
    };
}