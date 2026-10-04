#include "System/Scene/cmSceneSystem.h"

namespace cm
{
    SceneSystem::SceneSystem(gce::Services& coreServices, GameServices& gameServices)
        : m_LoggerService(coreServices.GetLoggerService()),
          m_InputService(coreServices.GetInputService()),
          m_WindowService(coreServices.GetWindowService()),
          m_CameraService(coreServices.GetCameraService()),
          m_StatisticsService(coreServices.GetStatisticsService())
    {
    }

    SceneSystem::~SceneSystem()
    {
    }

    void SceneSystem::Initialize()
    {
        m_InputService.DisableCursor();

        RegisterCamera();

        m_LoggerService.Info("Game is initialized.");
    }

    void SceneSystem::Update()
    {
        UpdateCamera();
    }

    void SceneSystem::Shutdown()
    {
        m_InputService.EnableCursor();

        m_LoggerService.Info("Game is shut down.");
    }

    void SceneSystem::RegisterCamera()
    {
        m_LoggerService.Info("Creating game camera.");

        m_CameraService.SetActiveCamera(&m_Camera);
    }

    void SceneSystem::UpdateCamera()
    {
        auto deltaTimeInSeconds = m_StatisticsService.GetDeltaTimeAsSeconds();

        m_Camera.HandleKeyboardInputs(m_InputService, deltaTimeInSeconds);
        m_Camera.HandleMouseInputs(m_InputService);
        m_Camera.UpdateCamera(m_WindowService);
    }
}  // namespace cm
