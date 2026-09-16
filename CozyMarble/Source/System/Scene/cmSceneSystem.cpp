#include "System/Scene/cmSceneSystem.h"

namespace cm
{
    SceneSystem::SceneSystem(gce::Services& coreServices, GameServices&)
        : m_LoggerService(coreServices.GetLoggerService())
    {
    }

    SceneSystem::~SceneSystem()
    {
    }

    void SceneSystem::Initialize()
    {
        m_LoggerService.Info("Game is initialized.");
    }

    void SceneSystem::Update()
    {
        // m_LoggerService.Info("Game is updated.");
    }

    void SceneSystem::Shutdown()
    {
        m_LoggerService.Info("Game is shut down.");
    }
}  // namespace cm
