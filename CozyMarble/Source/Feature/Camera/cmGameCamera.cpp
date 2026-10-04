#include "Feature/Camera/cmGameCamera.h"

#include <limits>

#include <glm/gtc/matrix_transform.hpp>

namespace cm
{
    GameCamera::GameCamera()
        : m_Fov(45.0),
          m_Sensitivity(0.1),
          m_CameraSpeed(1.0),
          m_Near(0.1),
          m_CameraPosition(0.0, 0.0, 0.0),
          m_CameraFront(0.0, 0.0, -1.0),
          m_WorldUp(0.0, 1.0, 0.0),
          m_Yaw(-90.0),
          m_Pitch(0.0),
          m_View(1.0),
          m_RotationOnlyView(1.0),
          m_Projection(1.0)
    {
    }

    GameCamera::~GameCamera()
    {
    }

    void GameCamera::SetCameraFov(double fovInDegrees)
    {
        m_Fov = fovInDegrees;
    }

    double GameCamera::GetCameraFov() const
    {
        return m_Fov;
    }

    void GameCamera::SetCameraPosition(const glm::dvec3& position)
    {
        m_CameraPosition = position;
    }

    const glm::dvec3& GameCamera::GetCameraPosition() const
    {
        return m_CameraPosition;
    }

    void GameCamera::SetCameraDirection(const glm::dvec3& direction)
    {
        const glm::dvec3 normalizedDirection = glm::normalize(direction);

        m_Yaw = glm::degrees(glm::atan(normalizedDirection.z, normalizedDirection.x));
        m_Pitch = glm::clamp(glm::degrees(glm::asin(normalizedDirection.y)), -89.0, 89.0);

        const double yawRadians = glm::radians(m_Yaw);
        const double pitchRadians = glm::radians(m_Pitch);

        m_CameraFront = glm::normalize(glm::dvec3(glm::cos(yawRadians) * glm::cos(pitchRadians), glm::sin(pitchRadians),
                                                  glm::sin(yawRadians) * glm::cos(pitchRadians)));
    }

    const glm::dvec3& GameCamera::GetCameraDirection() const
    {
        return m_CameraFront;
    }

    void GameCamera::SetCameraNear(double nearPlaneInMeters)
    {
        m_Near = nearPlaneInMeters;
    }

    double GameCamera::GetCameraNear() const
    {
        return m_Near;
    }

    void GameCamera::SetCameraFar(double /*farPlaneInMeters*/)
    {
    }

    double GameCamera::GetCameraFar() const
    {
        return std::numeric_limits<double>::infinity();
    }

    const glm::dmat4& GameCamera::GetViewMatrix() const
    {
        return m_View;
    }

    const glm::dmat4& GameCamera::GetRotationOnlyViewMatrix() const
    {
        return m_RotationOnlyView;
    }

    const glm::dmat4& GameCamera::GetProjectionMatrix() const
    {
        return m_Projection;
    }

    void GameCamera::SetCameraSensitivity(double sensitivity)
    {
        m_Sensitivity = sensitivity;
    }

    double GameCamera::GetCameraSensitivity() const
    {
        return m_Sensitivity;
    }

    void GameCamera::SetCameraSpeed(double cameraSpeedInMetersPerSeconds)
    {
        m_CameraSpeed = cameraSpeedInMetersPerSeconds;
    }

    double GameCamera::GetCameraSpeed() const
    {
        return m_CameraSpeed;
    }

    void GameCamera::HandleKeyboardInputs(gce::InputService& inputService, double deltaTimeInSeconds)
    {
        glm::dvec3 cameraRight = glm::normalize(glm::cross(m_CameraFront, m_WorldUp));

        if (inputService.IsKeyPressed(SDL_SCANCODE_W))
        {
            m_CameraPosition += m_CameraSpeed * m_CameraFront * deltaTimeInSeconds;
        }
        if (inputService.IsKeyPressed(SDL_SCANCODE_S))
        {
            m_CameraPosition -= m_CameraSpeed * m_CameraFront * deltaTimeInSeconds;
        }
        if (inputService.IsKeyPressed(SDL_SCANCODE_D))
        {
            m_CameraPosition += m_CameraSpeed * cameraRight * deltaTimeInSeconds;
        }
        if (inputService.IsKeyPressed(SDL_SCANCODE_A))
        {
            m_CameraPosition -= m_CameraSpeed * cameraRight * deltaTimeInSeconds;
        }
    }

    void GameCamera::HandleMouseInputs(gce::InputService& inputService)
    {
        glm::vec2 mouseDelta = inputService.GetMouseDelta();

        constexpr double deadZone = 0.001;
        if (static_cast<double>(glm::abs(mouseDelta.x)) < deadZone && static_cast<double>(glm::abs(mouseDelta.y)) < deadZone)
        {
            return;
        }

        double xOffset = static_cast<double>(mouseDelta.x) * m_Sensitivity;
        double yOffset = -static_cast<double>(mouseDelta.y) * m_Sensitivity;

        m_Yaw += xOffset;
        m_Pitch += yOffset;

        m_Pitch = glm::clamp(m_Pitch, -89.0, 89.0);

        double yawRadians = glm::radians(m_Yaw);
        double pitchRadians = glm::radians(m_Pitch);

        glm::dvec3 direction(0.0);
        direction.x = cos(yawRadians) * cos(pitchRadians);
        direction.y = sin(pitchRadians);
        direction.z = sin(yawRadians) * cos(pitchRadians);
        m_CameraFront = glm::normalize(direction);
    }

    void GameCamera::UpdateCamera(gce::WindowService& windowService)
    {
        m_View = glm::lookAt(m_CameraPosition, m_CameraPosition + m_CameraFront, m_WorldUp);
        m_RotationOnlyView = glm::dmat4(glm::dmat3(m_View));

        glm::ivec2 windowSize = windowService.GetFramebufferSize();
        if (windowSize.x == 0 || windowSize.y == 0)
        {
            m_Projection = glm::dmat4(1.0);
        }
        else
        {
            m_Projection = glm::infinitePerspective(
                glm::radians(m_Fov), static_cast<double>(windowSize.x) / static_cast<double>(windowSize.y), m_Near);

            m_Projection[2][2] = 0.0;
            m_Projection[3][2] = m_Near;
        }
    }
}  // namespace cm