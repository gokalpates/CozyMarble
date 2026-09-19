#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>

#include <Core/gceISystem.h>
#include <Core/gceServices.h>

#include "Core/cmGameServices.h"

namespace cm
{
    class SceneSystem : public gce::ISystem
    {
        public:
            SceneSystem(gce::Services& coreServices, GameServices& gameServices);
            ~SceneSystem() override;

            void Initialize() override;
            void Update() override;
            void Shutdown() override;

        private:
            void CreateBodies();
            void DestroyBodies();

            gce::LoggerService& m_LoggerService;
            PhysicsService& m_PhysicsService;

            JPH::BodyID m_PlatformBodyId;
            JPH::BodyID m_MarbleBodyId;
    };
}  // namespace cm
