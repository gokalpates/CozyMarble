#include "Core/cmGameServices.h"

namespace cm
{
    GameServices::GameServices(gce::Services& services) : m_PhysicsService(services)
    {
    }

    void GameServices::Initialize()
    {
        m_PhysicsService.Initialize();
    }

    void GameServices::Shutdown()
    {
        m_PhysicsService.Shutdown();
    }

    PhysicsService& GameServices::GetPhysicsService()
    {
        return m_PhysicsService;
    }
}  // namespace cm