#pragma once

#include <glm/glm.hpp>

namespace cm
{
    struct BoxShapeComponent
    {
            BoxShapeComponent() : m_HalfExtents(glm::vec3(0.5f))
            {
            }

            BoxShapeComponent(const glm::vec3& halfExtents) : m_HalfExtents(halfExtents)
            {
            }

            glm::vec3 m_HalfExtents;
    };
}  // namespace cm