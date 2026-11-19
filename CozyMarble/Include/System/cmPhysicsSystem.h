#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyManager.h>

#include <Core/gceISystem.h>
#include <Core/gceServices.h>

#include "Core/cmGameServices.h"

namespace cm
{
    class PhysicsSystem : public gce::ISystem
    {
        public:
            PhysicsSystem(gce::Services& services, GameServices& gameServices);
            ~PhysicsSystem() override;

            void Initialize() override;
            void Update() override;
            void Shutdown() override;

        private:
            void InitializeDrawSettings();

            void AddSceneSwitchHooks();
            void ConnectPhysicsBodyDestroyedListener();
            void DisconnectPhysicsBodyDestroyedListener();
            void OnPhysicsBodyDestroyed(entt::registry& registry, entt::entity entity);

            void CreateBodies();
            void DrawBodies();
            void RenderPhysicsSettingsPanel();
            void UpdatePhysics();
            void UpdateTransforms();

            gce::CameraService& m_CameraService;
            gce::StatisticsService& m_StatisticsService;
            gce::SimulationStateService& m_SimulationStateService;
            gce::SceneService& m_SceneService;
            gce::LoggerService& m_LoggerService;
            PhysicsService& m_PhysicsService;

            JPH::BodyManager::DrawSettings m_DrawSettings;
    };
}  // namespace cm