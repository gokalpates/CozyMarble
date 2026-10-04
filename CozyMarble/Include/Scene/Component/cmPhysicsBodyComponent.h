#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>

namespace cm
{
    struct PhysicsBodyComponent
    {
            PhysicsBodyComponent(const JPH::BodyID& bodyId) : m_BodyId(bodyId)
            {
            }

            JPH::BodyID m_BodyId;
    };
}  // namespace cm
