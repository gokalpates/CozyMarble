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
            gce::CameraService& m_CameraService;
            gce::StatisticsService& m_StatisticsService;
            PhysicsService& m_PhysicsService;
    };
}