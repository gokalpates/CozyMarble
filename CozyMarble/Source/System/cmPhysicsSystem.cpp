#include "System/cmPhysicsSystem.h"

namespace cm
{
    PhysicsSystem::PhysicsSystem(gce::Services& services, GameServices& gameServices)
        : m_CameraService(services.GetCameraService()),
          m_StatisticsService(services.GetStatisticsService()),
          m_SimulationStateService(services.GetSimulationStateService()),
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
        if (m_SimulationStateService.GetCurrentState() == gce::SimulationState::Running)
        {
            CreatePendingBodies();
            StepPhysics();
        }

        VisualizePhysics();
    }

    void PhysicsSystem::Shutdown()
    {
    }

    void PhysicsSystem::CreatePendingBodies()
    {
    }

    void PhysicsSystem::StepPhysics()
    {
        auto deltaTimeInSeconds = m_StatisticsService.GetDeltaTimeAsSeconds();
        m_PhysicsService.Step(deltaTimeInSeconds);
    }

    void PhysicsSystem::VisualizePhysics()
    {
        auto* activeCamera = m_CameraService.GetActiveCamera();
        m_PhysicsService.DebugDraw(activeCamera->GetCameraPosition());
    }
}  // namespace cm