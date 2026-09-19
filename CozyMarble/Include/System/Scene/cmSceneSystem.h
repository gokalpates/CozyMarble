#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>

#include <Core/gceISystem.h>
#include <Core/gceServices.h>

#include "Core/cmGameServices.h"
#include "Feature/Camera/cmGameCamera.h"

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
            void RegisterCamera();
            void UpdateCamera();
            void CreateBodies();
            void DestroyBodies();

            gce::LoggerService& m_LoggerService;
            gce::InputService& m_InputService;
            gce::WindowService& m_WindowService;
            gce::CameraService& m_CameraService;
            gce::StatisticsService& m_StatisticsService;
            PhysicsService& m_PhysicsService;

            GameCamera m_Camera;
            JPH::BodyID m_PlatformBodyId;
            JPH::BodyID m_MarbleBodyId;
            JPH::BodyID m_BoxBodyId;
    };
}  // namespace cm
