#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyActivationListener.h>

namespace cm
{
    class BodyActivationListener : public JPH::BodyActivationListener
    {
        public:
            BodyActivationListener() = default;
            ~BodyActivationListener() override = default;

            void OnBodyActivated(const JPH::BodyID& /*inBodyID*/, uint64_t /*inBodyUserData*/) override
            {
                // Custom implementation for body activation
            }

            void OnBodyDeactivated(const JPH::BodyID& /*inBodyID*/, uint64_t /*inBodyUserData*/) override
            {
                // Custom implementation for body deactivation
            }
    };
}  // namespace cm