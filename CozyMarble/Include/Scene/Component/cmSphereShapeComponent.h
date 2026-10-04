#pragma once

namespace cm
{
    struct SphereShapeComponent
    {
            SphereShapeComponent() : m_Radius(0.5f)
            {
            }

            SphereShapeComponent(float radius) : m_Radius(radius)
            {
            }

            float m_Radius;
    };
}  // namespace cm