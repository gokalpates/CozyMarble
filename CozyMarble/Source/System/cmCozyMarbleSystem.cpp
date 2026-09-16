#include "System/cmCozyMarbleSystem.h"

#include "System/Scene/cmSceneSystem.h"

namespace cm
{
    CozyMarbleSystem::CozyMarbleSystem(gce::Services& coreServices, GameServices& gameServices)
        : m_CoreServices(coreServices), m_GameServices(gameServices), m_SystemService(coreServices.GetSystemService())
    {
    }

    CozyMarbleSystem::~CozyMarbleSystem()
    {
    }

    void CozyMarbleSystem::Initialize()
    {
        RegisterSceneSystems();
    }

    void CozyMarbleSystem::Update()
    {
    }

    void CozyMarbleSystem::Shutdown()
    {
    }

    void CozyMarbleSystem::RegisterSceneSystems()
    {
        m_SystemService.AddSceneSystem("Scene System", std::make_unique<SceneSystem>(m_CoreServices, m_GameServices));
    }
}  // namespace cm
