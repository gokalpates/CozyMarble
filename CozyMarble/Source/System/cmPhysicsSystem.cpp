#include "System/cmPhysicsSystem.h"

#include <imgui.h>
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
        InitializeDrawSettings();
        AddSceneSwitchHooks();
    }

    void PhysicsSystem::Update()
    {
        CreateBodies();
        DrawBodies();

        auto currentSimulationState = m_SimulationStateService.GetCurrentState();
        if (currentSimulationState == gce::SimulationState::Idle)
        {
            RenderPhysicsSettingsPanel();
        }

        if (currentSimulationState == gce::SimulationState::Running)
        {
            UpdatePhysics();
            UpdateTransforms();
        }
    }

    void PhysicsSystem::Shutdown()
    {
    }

    void PhysicsSystem::InitializeDrawSettings()
    {
        m_DrawSettings.mDrawShape = false;
        m_DrawSettings.mDrawShapeWireframe = true;
        m_DrawSettings.mDrawShapeColor = JPH::BodyManager::EShapeColor::InstanceColor;
    }

    void PhysicsSystem::AddSceneSwitchHooks()
    {
        auto onSceneEnter = [this](const std::string& sceneID) { ConnectPhysicsBodyDestroyedListener(); };
        auto onSceneExit = [this](const std::string& sceneID) { DisconnectPhysicsBodyDestroyedListener(); };

        m_SceneService.AddSceneSwitchHooks(onSceneEnter, onSceneExit);
    }

    void PhysicsSystem::ConnectPhysicsBodyDestroyedListener()
    {
        auto& registry = m_SceneService.GetActiveScene().GetRegistry();
        registry.on_destroy<PhysicsBodyComponent>().connect<&PhysicsSystem::OnPhysicsBodyDestroyed>(this);
    }

    void PhysicsSystem::DisconnectPhysicsBodyDestroyedListener()
    {
        auto& registry = m_SceneService.GetActiveScene().GetRegistry();
        registry.on_destroy<PhysicsBodyComponent>().disconnect<&PhysicsSystem::OnPhysicsBodyDestroyed>(this);
    }

    void PhysicsSystem::OnPhysicsBodyDestroyed(entt::registry& registry, entt::entity entity)
    {
        const auto& physicsBodyComponent = registry.get<PhysicsBodyComponent>(entity);
        m_PhysicsService.DestroyBody(physicsBodyComponent.m_BodyId);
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

            if (!shape)
            {
                m_LoggerService.Warning("Could not create shape for body. ");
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
                m_LoggerService.Warning("Could not create physics body for entity.");
                continue;
            }

            registry.emplace<PhysicsBodyComponent>(entity, bodyId);
        }
    }

    void PhysicsSystem::DrawBodies()
    {
        auto* activeCamera = m_CameraService.GetActiveCamera();
        m_PhysicsService.DebugDraw(m_DrawSettings, activeCamera->GetCameraPosition());
    }

    void PhysicsSystem::RenderPhysicsSettingsPanel()
    {
        if (ImGui::Begin("Physics Settings"))
        {
            if (ImGui::CollapsingHeader("Draw Settings"))
            {
                ImGui::Checkbox("Draw shape", &m_DrawSettings.mDrawShape);
                if (m_DrawSettings.mDrawShape)
                {
                    ImGui::Indent();

                    if (ImGui::RadioButton("Fill", !m_DrawSettings.mDrawShapeWireframe))
                    {
                        m_DrawSettings.mDrawShapeWireframe = false;
                    }

                    ImGui::SameLine();

                    if (ImGui::RadioButton("Wireframe", m_DrawSettings.mDrawShapeWireframe))
                    {
                        m_DrawSettings.mDrawShapeWireframe = true;
                    }

                    ImGui::Unindent();
                }

                ImGui::Checkbox("Draw bounding box", &m_DrawSettings.mDrawBoundingBox);
                ImGui::Checkbox("Draw velocity", &m_DrawSettings.mDrawVelocity);
            }
        }
        ImGui::End();
    }

    void PhysicsSystem::UpdatePhysics()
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

            const PhysicsBodyComponent& physicsBodyComponent = transformUpdateView.get<PhysicsBodyComponent>(entity);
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
}  // namespace cm