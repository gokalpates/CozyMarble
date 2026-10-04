#include "System/cmPhysicsSystem.h"

#include <glm/gtc/quaternion.hpp>

#include <imgui.h>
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
        m_DebugDrawSettings.mDrawShape = true;
        m_DebugDrawSettings.mDrawShapeWireframe = true;
    }

    PhysicsSystem::~PhysicsSystem()
    {
    }

    void PhysicsSystem::Initialize()
    {
    }

    void PhysicsSystem::Update()
    {
        CreateBodies();
        DebugDrawBodies();

        auto currentSimulationState = m_SimulationStateService.GetCurrentState();
        if (currentSimulationState == gce::SimulationState::Idle)
        {
            DrawPhysicsSettingsPanel();
        }

        if (currentSimulationState == gce::SimulationState::Running)
        {
            StepPhysics();
            UpdateTransforms();
        }
    }

    void PhysicsSystem::Shutdown()
    {
    }

    void PhysicsSystem::CreateBodies()
    {
        entt::registry& registry = m_SceneService.GetActiveScene().GetRegistry();

        auto pendingBodiesView = registry.view<gce::TransformComponent, gce::HierarchyComponent, RigidbodyComponent>(
            entt::exclude<PhysicsBodyComponent>);

        for (auto entity : pendingBodiesView)
        {
            const auto& hierarchyComponent = pendingBodiesView.get<gce::HierarchyComponent>(entity);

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

            const auto& transformComponent = pendingBodiesView.get<gce::TransformComponent>(entity);
            const auto& rigidBodyComponent = pendingBodiesView.get<RigidbodyComponent>(entity);

            const glm::dvec3& position = transformComponent.m_LocalPosition;
            const glm::dquat rotation = glm::dquat(glm::radians(transformComponent.m_LocalRotation));

            JPH::BodyCreationSettings bodySettings{};
            bodySettings.SetShape(shape);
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

    void PhysicsSystem::UpdateTransforms()
    {
        gce::Scene& activeScene = m_SceneService.GetActiveScene();
        entt::registry& registry = activeScene.GetRegistry();

        auto transformUpdateView = registry.view<gce::TransformComponent, RigidbodyComponent, PhysicsBodyComponent>();

        JPH::BodyInterface& bodyInterface = m_PhysicsService.GetPhysicsSystem().GetBodyInterface();

        for (entt::entity entity : transformUpdateView)
        {
            const RigidbodyComponent& rigidbodyComponent = transformUpdateView.get<RigidbodyComponent>(entity);
            if (rigidbodyComponent.m_MotionType == MotionType::Static)
            {
                continue;
            }

            const PhysicsBodyComponent& physicsBodyComponent = registry.get<PhysicsBodyComponent>(entity);
            if (!bodyInterface.IsActive(physicsBodyComponent.m_BodyId))
            {
                continue;
            }

            JPH::RVec3 position;
            JPH::Quat rotation;
            bodyInterface.GetPositionAndRotation(physicsBodyComponent.m_BodyId, position, rotation);

            gce::TransformComponent& transformComponent = registry.get<gce::TransformComponent>(entity);
            transformComponent.m_LocalPosition = glm::dvec3(position.GetX(), position.GetY(), position.GetZ());
            transformComponent.m_LocalRotation =
                glm::degrees(glm::eulerAngles(glm::dquat(rotation.GetW(), rotation.GetX(), rotation.GetY(), rotation.GetZ())));
            activeScene.SetEntityTransformDirty(entity);
        }
    }

    void PhysicsSystem::DebugDrawBodies()
    {
        auto* activeCamera = m_CameraService.GetActiveCamera();
        m_PhysicsService.DebugDraw(m_DebugDrawSettings, activeCamera->GetCameraPosition());
    }

    void PhysicsSystem::DrawPhysicsSettingsPanel()
    {
        if (ImGui::Begin("Physics Settings"))
        {
            ImGui::Checkbox("Draw shape", &m_DebugDrawSettings.mDrawShape);
            ImGui::Checkbox("Draw shape wireframe", &m_DebugDrawSettings.mDrawShapeWireframe);

            const char* shapeColorNames[] = {"Instance", "Shape type", "Motion type", "Sleep", "Island", "Material"};
            int shapeColorIndex = static_cast<int>(m_DebugDrawSettings.mDrawShapeColor);
            if (ImGui::Combo("Shape color", &shapeColorIndex, shapeColorNames, IM_ARRAYSIZE(shapeColorNames)))
            {
                m_DebugDrawSettings.mDrawShapeColor = static_cast<JPH::BodyManager::EShapeColor>(shapeColorIndex);
            }

            ImGui::Checkbox("Draw bounding box", &m_DebugDrawSettings.mDrawBoundingBox);
            ImGui::Checkbox("Draw center of mass transform", &m_DebugDrawSettings.mDrawCenterOfMassTransform);
            ImGui::Checkbox("Draw world transform", &m_DebugDrawSettings.mDrawWorldTransform);
            ImGui::Checkbox("Draw velocity", &m_DebugDrawSettings.mDrawVelocity);
            ImGui::Checkbox("Draw mass and inertia", &m_DebugDrawSettings.mDrawMassAndInertia);
            ImGui::Checkbox("Draw sleep stats", &m_DebugDrawSettings.mDrawSleepStats);
        }
        ImGui::End();
    }
}  // namespace cm