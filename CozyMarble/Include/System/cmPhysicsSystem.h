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
            void CreatePendingBodies();
            void StepPhysics();
            void VisualizePhysics();

            gce::CameraService& m_CameraService;
            gce::StatisticsService& m_StatisticsService;
            gce::SimulationStateService& m_SimulationStateService;
            PhysicsService& m_PhysicsService;
    };
}  // namespace cm