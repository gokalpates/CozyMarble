#include "System/cmPhysicsSystem.h"

namespace cm
{
    PhysicsSystem::PhysicsSystem(gce::Services& services, GameServices& gameServices)
        : m_CameraService(services.GetCameraService()),
          m_StatisticsService(services.GetStatisticsService()),
          m_PhysicsService(gameServices.GetPhysicsService())
    {
    }

    PhysicsSystem::~PhysicsSystem()
    {
    }

    void PhysicsSystem::Initialize()
    {
    }

    void PhysicsSystem::Update()
    {
        auto* activeCamera = m_CameraService.GetActiveCamera();
        m_PhysicsService.UpdateCameraPosition(activeCamera->GetCameraPosition());

        auto deltaTimeInSeconds = m_StatisticsService.GetDeltaTimeAsSeconds();
        m_PhysicsService.Step(deltaTimeInSeconds);
    }

    void PhysicsSystem::Shutdown()
    {
    }
}  // namespace cm