#pragma once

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
            void InitializeCamera();
            void RegisterCamera();
            void UpdateCamera();

            gce::LoggerService& m_LoggerService;
            gce::InputService& m_InputService;
            gce::WindowService& m_WindowService;
            gce::CameraService& m_CameraService;
            gce::StatisticsService& m_StatisticsService;

            GameCamera m_Camera;
    };
}  // namespace cm
