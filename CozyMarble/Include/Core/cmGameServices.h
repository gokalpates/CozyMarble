#pragma once

#include <Core/gceServices.h>

#include "Physics/cmPhysicsService.h"

namespace cm
{
    class GameServices
    {
        public:
            GameServices(gce::Services& services);
            ~GameServices() = default;

            void Initialize();
            void Shutdown();

            PhysicsService& GetPhysicsService();
        private:
            PhysicsService m_PhysicsService;
    };
}  // namespace cm