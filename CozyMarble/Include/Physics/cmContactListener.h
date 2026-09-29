#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/ContactListener.h>

namespace cm
{
    class ContactListener : public JPH::ContactListener
    {
        public:
            ContactListener() = default;
            ~ContactListener() override = default;

            JPH::ValidateResult OnContactValidate(const JPH::Body& /*inBody1*/,
                                                  const JPH::Body& /*inBody2*/,
                                                  JPH::RVec3Arg /*inBaseOffset*/,
                                                  const JPH::CollideShapeResult& /*inCollisionResult*/) override
            {
                // Custom implementation for contact validation
                return JPH::ValidateResult::AcceptAllContactsForThisBodyPair;
            }

            void OnContactAdded(const JPH::Body& /*inBody1*/,
                                const JPH::Body& /*inBody2*/,
                                const JPH::ContactManifold& /*inManifold*/,
                                JPH::ContactSettings& /*ioSettings*/) override
            {
                // Custom implementation for contact added
            }

            void OnContactPersisted(const JPH::Body& /*inBody1*/,
                                    const JPH::Body& /*inBody2*/,
                                    const JPH::ContactManifold& /*inManifold*/,
                                    JPH::ContactSettings& /*ioSettings*/) override
            {
                // Custom implementation for contact persisted
            }

            void OnContactRemoved(const JPH::SubShapeIDPair& /*inSubShapePair*/) override
            {
                // Custom implementation for contact removed
            }
    };
}  // namespace cm