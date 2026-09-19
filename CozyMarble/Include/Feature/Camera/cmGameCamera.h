#pragma once

#include "Core/gceICamera.h"
#include "Core/gceServices.h"

namespace cm
{
    class GameCamera : public gce::ICamera
    {
        public:
            GameCamera();
            ~GameCamera() override;

            void SetCameraFov(double fovInDegrees) override;
            double GetCameraFov() const override;

            void SetCameraPosition(const glm::dvec3& position) override;
            const glm::dvec3& GetCameraPosition() const override;

            void SetCameraDirection(const glm::dvec3& direction) override;
            const glm::dvec3& GetCameraDirection() const override;

            void SetCameraNear(double nearPlaneInMeters) override;
            double GetCameraNear() const override;

            void SetCameraFar(double farPlaneInMeters) override;
            double GetCameraFar() const override;

            const glm::dmat4& GetViewMatrix() const override;
            const glm::dmat4& GetRotationOnlyViewMatrix() const override;
            const glm::dmat4& GetProjectionMatrix() const override;

            void SetCameraSensitivity(double sensitivity);
            double GetCameraSensitivity() const;

            void SetCameraSpeed(double cameraSpeedInMetersPerSeconds);
            double GetCameraSpeed() const;

            void HandleKeyboardInputs(gce::InputService& inputService, double deltaTimeInSeconds);
            void HandleMouseInputs(gce::InputService& inputService);
            void UpdateCamera(gce::WindowService& windowService);

        private:
            double m_Fov;
            double m_Sensitivity;
            double m_CameraSpeed;
            double m_Near;

            glm::dvec3 m_CameraPosition;
            glm::dvec3 m_CameraFront;
            glm::dvec3 m_WorldUp;

            double m_Yaw;
            double m_Pitch;
            double m_LastX;
            double m_LastY;

            glm::dmat4 m_View;
            glm::dmat4 m_RotationOnlyView;
            glm::dmat4 m_Projection;
    };
}  // namespace cm