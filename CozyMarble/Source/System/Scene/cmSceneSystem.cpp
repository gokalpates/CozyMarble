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
        InitializeCamera();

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

    void SceneSystem::InitializeCamera()
    {
        m_Camera.SetCameraPosition(glm::dvec3(0.0, 10.0, -25.0));
        m_Camera.SetCameraDirection(glm::dvec3(0.0, -1.0, 2.0));
        m_Camera.SetCameraSpeed(8.0);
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
