#include "System/Scene/cmSceneSystem.h"

#include <Jolt/Physics/EActivation.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>

#include "Physics/cmObjectLayers.h"

namespace cm
{
    SceneSystem::SceneSystem(gce::Services& coreServices, GameServices& gameServices)
        : m_LoggerService(coreServices.GetLoggerService()),
          m_InputService(coreServices.GetInputService()),
          m_WindowService(coreServices.GetWindowService()),
          m_CameraService(coreServices.GetCameraService()),
          m_StatisticsService(coreServices.GetStatisticsService()),
          m_PhysicsService(gameServices.GetPhysicsService())
    {
    }

    SceneSystem::~SceneSystem()
    {
    }

    void SceneSystem::Initialize()
    {
        m_InputService.DisableCursor();

        RegisterCamera();
        CreateBodies();

        m_LoggerService.Info("Game is initialized.");
    }

    void SceneSystem::Update()
    {
        UpdateCamera();
    }

    void SceneSystem::Shutdown()
    {
        DestroyBodies();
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

    void SceneSystem::CreateBodies()
    {
        m_LoggerService.Info("Creating bodies.");

        JPH::PhysicsSystem& physicsSystem = m_PhysicsService.GetPhysicsSystem();
        JPH::BodyInterface& bodyInterface = physicsSystem.GetBodyInterface();

        // Static platform whose top surface sits at y = 0.
        JPH::BodyCreationSettings platformSettings(new JPH::BoxShape(JPH::Vec3(10.0f, 0.5f, 10.0f)), JPH::RVec3(0.0, -0.5, 0.0),
                                                   JPH::Quat::sIdentity(), JPH::EMotionType::Static, ObjectLayers::NonMoving);
        m_PlatformBodyId = bodyInterface.CreateAndAddBody(platformSettings, JPH::EActivation::DontActivate);

        // Dynamic sphere dropped from 10 meters.
        JPH::BodyCreationSettings marbleSettings(new JPH::SphereShape(0.5f), JPH::RVec3(0.0, 10.0, 0.0), JPH::Quat::sIdentity(),
                                                 JPH::EMotionType::Dynamic, ObjectLayers::Moving);
        m_MarbleBodyId = bodyInterface.CreateAndAddBody(marbleSettings, JPH::EActivation::Activate);

        // Dynamic 1 m box dropped from 15 meters, offset in the xz plane from the marble so it lands off-center on it.
        JPH::BodyCreationSettings boxSettings(new JPH::BoxShape(JPH::Vec3(0.5f, 0.5f, 0.5f)), JPH::RVec3(0.3, 15.0, 0.2),
                                              JPH::Quat::sIdentity(), JPH::EMotionType::Dynamic, ObjectLayers::Moving);
        m_BoxBodyId = bodyInterface.CreateAndAddBody(boxSettings, JPH::EActivation::Activate);

        if (m_PlatformBodyId.IsInvalid() || m_MarbleBodyId.IsInvalid() || m_BoxBodyId.IsInvalid())
        {
            m_LoggerService.Error("Failed to create one or more bodies.");
        }

        physicsSystem.OptimizeBroadPhase();
    }

    void SceneSystem::DestroyBodies()
    {
        m_LoggerService.Info("Destroying bodies.");

        JPH::BodyInterface& bodyInterface = m_PhysicsService.GetPhysicsSystem().GetBodyInterface();

        for (JPH::BodyID* bodyId : {&m_BoxBodyId, &m_MarbleBodyId, &m_PlatformBodyId})
        {
            if (bodyId->IsInvalid())
            {
                continue;
            }

            bodyInterface.RemoveBody(*bodyId);
            bodyInterface.DestroyBody(*bodyId);
            *bodyId = JPH::BodyID();
        }
    }
}  // namespace cm
