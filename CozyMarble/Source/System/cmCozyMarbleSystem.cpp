#include "System/cmCozyMarbleSystem.h"

#include <string>
#include <unordered_map>

#include <Scene/gceComponentSerializer.h>
#include <Scene/gceSceneSerializer.h>

#include "Scene/Component/cmSphereShapeComponent.h"
#include "Scene/Component/cmBoxShapeComponent.h"
#include "Scene/Component/cmRigidbodyComponent.h"
#include "System/Scene/cmSceneSystem.h"

namespace cm
{
    CozyMarbleSystem::CozyMarbleSystem(gce::Services& coreServices, GameServices& gameServices)
        : m_CoreServices(coreServices),
          m_GameServices(gameServices),
          m_LoggerService(coreServices.GetLoggerService()),
          m_SystemService(coreServices.GetSystemService()),
          m_SceneService(coreServices.GetSceneService())
    {
    }

    CozyMarbleSystem::~CozyMarbleSystem()
    {
    }

    void CozyMarbleSystem::Initialize()
    {
        SetSceneSerializer();
        RegisterSceneSystems();
    }

    void CozyMarbleSystem::Update()
    {
    }

    void CozyMarbleSystem::Shutdown()
    {
    }

    void CozyMarbleSystem::SetSceneSerializer()
    {
        m_LoggerService.Info("Setting scene serializer.");

        std::unordered_map<std::string, gce::ComponentSerializer> componentSerializers;

        componentSerializers["SphereShapeComponent"] = {
            [](const entt::registry& registry, entt::entity entity) -> bool
            { return registry.any_of<SphereShapeComponent>(entity); },

            [](const entt::registry& registry, entt::entity entity, nlohmann::json& json)
            {
                const auto& sphereShapeComponent = registry.get<SphereShapeComponent>(entity);

                json["Radius"] = sphereShapeComponent.m_Radius;
            },

            [](const nlohmann::json& json) -> bool { return json.contains("SphereShapeComponent"); },

            [](entt::registry& registry, entt::entity entity, const nlohmann::json& json)
            {
                const auto& sphereShapeComponentJson = json["SphereShapeComponent"];

                registry.emplace<SphereShapeComponent>(entity, sphereShapeComponentJson["Radius"].get<float>());
            }};

        componentSerializers["BoxShapeComponent"] = {
            [](const entt::registry& registry, entt::entity entity) -> bool
            { return registry.any_of<BoxShapeComponent>(entity); },

            [](const entt::registry& registry, entt::entity entity, nlohmann::json& json)
            {
                const auto& boxShapeComponent = registry.get<BoxShapeComponent>(entity);

                json["HalfExtents"] = {boxShapeComponent.m_HalfExtents.x, boxShapeComponent.m_HalfExtents.y,
                                       boxShapeComponent.m_HalfExtents.z};
            },

            [](const nlohmann::json& json) -> bool { return json.contains("BoxShapeComponent"); },

            [](entt::registry& registry, entt::entity entity, const nlohmann::json& json)
            {
                const auto& halfExtentsJson = json["BoxShapeComponent"]["HalfExtents"];
                auto halfExtents = glm::vec3(halfExtentsJson[0].get<float>(), halfExtentsJson[1].get<float>(),
                                             halfExtentsJson[2].get<float>());

                registry.emplace<BoxShapeComponent>(entity, halfExtents);
            }};

        componentSerializers["RigidbodyComponent"] = {
            [](const entt::registry& registry, entt::entity entity) -> bool
            { return registry.any_of<RigidbodyComponent>(entity); },

            [](const entt::registry& registry, entt::entity entity, nlohmann::json& json)
            {
                const auto& rigidbodyComponent = registry.get<RigidbodyComponent>(entity);

                json["MotionType"] = MotionTypeToString(rigidbodyComponent.m_MotionType);
                json["Friction"] = rigidbodyComponent.m_Friction;
                json["Restitution"] = rigidbodyComponent.m_Restitution;
                json["Mass"] = rigidbodyComponent.m_Mass;
            },

            [](const nlohmann::json& json) -> bool { return json.contains("RigidbodyComponent"); },

            [](entt::registry& registry, entt::entity entity, const nlohmann::json& json)
            {
                const auto& rigidbodyComponentJson = json["RigidbodyComponent"];

                auto motionType = MotionTypeFromString(rigidbodyComponentJson["MotionType"].get<std::string>()).value();

                registry.emplace<RigidbodyComponent>(entity, motionType, rigidbodyComponentJson["Friction"].get<float>(),
                                                     rigidbodyComponentJson["Restitution"].get<float>(),
                                                     rigidbodyComponentJson["Mass"].get<float>());
            }};

        // SceneSerializer's constructor registers the engine's default component serializers first, then adds these.
        m_SceneService.SetSceneSerializer(gce::SceneSerializer(componentSerializers));
    }

    void CozyMarbleSystem::RegisterSceneSystems()
    {
        m_LoggerService.Info("Registering scene systems.");

        m_SystemService.AddSceneSystem("Scene System", std::make_unique<SceneSystem>(m_CoreServices, m_GameServices));
    }
}  // namespace cm
