#pragma once

#include "Physics/cmMotionType.h"

namespace cm
{
    struct RigidbodyComponent
    {
            RigidbodyComponent() : m_MotionType(MotionType::Dynamic), m_Friction(0.2f), m_Restitution(0.0f), m_Mass(1.0f)
            {
            }

            RigidbodyComponent(MotionType motionType, float friction, float restitution, float mass)
                : m_MotionType(motionType), m_Friction(friction), m_Restitution(restitution), m_Mass(mass)
            {
            }

            MotionType m_MotionType;
            float m_Friction;
            float m_Restitution;
            float m_Mass;
    };
}  // namespace cm
