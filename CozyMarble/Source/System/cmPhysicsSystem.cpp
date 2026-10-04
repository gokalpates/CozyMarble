#include "System/cmPhysicsSystem.h"

#include <glm/gtc/quaternion.hpp>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

#include <Scene/Component/gceTransformComponent.h>
#include <Scene/Component/gceHierarchyComponent.h>

#include "Physics/cmMotionType.h"
#include "Physics/cmObjectLayers.h"
#include "Scene/Component/cmRigidbodyComponent.h"
#include "Scene/Component/cmPhysicsBodyComponent.h"
#include "Scene/Component/cmSphereShapeComponent.h"
#include "Scene/Component/cmBoxShapeComponent.h"

namespace cm
{
    PhysicsSystem::PhysicsSystem(gce::Services& services, GameServices& gameServices)
        : m_CameraService(services.GetCameraService()),
          m_StatisticsService(services.GetStatisticsService()),
          m_SimulationStateService(services.GetSimulationStateService()),
          m_SceneService(services.GetSceneService()),
          m_LoggerService(services.GetLoggerService()),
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
        entt::registry& registry = m_SceneService.GetActiveScene().GetRegistry();

        auto pendingView = registry.view<gce::TransformComponent, gce::HierarchyComponent, RigidbodyComponent>(
            entt::exclude<PhysicsBodyComponent>);
        for (auto entity : pendingView)
        {
            const auto& hierarchyComponent = pendingView.get<gce::HierarchyComponent>(entity);

            constexpr int32_t kRootLevelEntity = 0;
            if (hierarchyComponent.m_DepthLevel != kRootLevelEntity)
            {
                m_LoggerService.Warning("Physics system only supports root level entities.");
                continue;
            }

            JPH::Ref<JPH::Shape> shape = nullptr;
            if (registry.any_of<SphereShapeComponent>(entity))
            {
                const auto& sphereShapeComponent = registry.get<SphereShapeComponent>(entity);
                shape = m_PhysicsService.CreateSphereShape(sphereShapeComponent.m_Radius);
            }
            else if (registry.any_of<BoxShapeComponent>(entity))
            {
                const auto& boxShapeComponent = registry.get<BoxShapeComponent>(entity);
                shape = m_PhysicsService.CreateBoxShape(boxShapeComponent.m_HalfExtents);
            }
            else
            {
                m_LoggerService.Warning("Could not find any shape to create for body.");
                continue;
            }

            const auto& transformComponent = pendingView.get<gce::TransformComponent>(entity);
            const auto& rigidBodyComponent = pendingView.get<RigidbodyComponent>(entity);

            JPH::BodyCreationSettings bodySettings{};
            bodySettings.SetShape(shape);

            const glm::dvec3& position = transformComponent.m_LocalPosition;
            const glm::dquat rotation = glm::dquat(glm::radians(transformComponent.m_LocalRotation));

            bodySettings.mPosition = JPH::RVec3(position.x, position.y, position.z);
            bodySettings.mRotation = JPH::Quat(static_cast<float>(rotation.x), static_cast<float>(rotation.y),
                                               static_cast<float>(rotation.z), static_cast<float>(rotation.w));
            bodySettings.mMotionType = ToJoltMotionType(rigidBodyComponent.m_MotionType);
            bodySettings.mObjectLayer = GetObjectLayer(rigidBodyComponent.m_MotionType);
            bodySettings.mFriction = rigidBodyComponent.m_Friction;
            bodySettings.mRestitution = rigidBodyComponent.m_Restitution;
            bodySettings.mUserData = static_cast<JPH::uint64>(entity);

            if (rigidBodyComponent.m_MotionType == MotionType::Dynamic)
            {
                bodySettings.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
                bodySettings.mMassPropertiesOverride.mMass = rigidBodyComponent.m_Mass;
            }

            JPH::BodyID bodyId = m_PhysicsService.CreateBody(bodySettings);
            if (bodyId.IsInvalid())
            {
                continue;
            }

            registry.emplace<PhysicsBodyComponent>(entity, bodyId);
        }
    }

    void PhysicsSystem::StepPhysics()
    {
        auto deltaTimeInSeconds = m_StatisticsService.GetDeltaTimeAsSeconds();
        m_PhysicsService.Step(deltaTimeInSeconds);
    }

    void PhysicsSystem::VisualizePhysics()
    {
        JPH::BodyManager::DrawSettings drawSettings{};
        drawSettings.mDrawShape = true;
        drawSettings.mDrawShapeWireframe = true;

        auto* activeCamera = m_CameraService.GetActiveCamera();
        m_PhysicsService.DebugDraw(drawSettings, activeCamera->GetCameraPosition());
    }
}  // namespace cm