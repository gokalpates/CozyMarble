#pragma once

#include <Core/gceServices.h>

namespace cm
{
    class PhysicsService
    {
        public:
            PhysicsService(gce::Services& services);
            ~PhysicsService() = default;

            void Initialize();
            void Shutdown();

        private:
            gce::LoggerService& m_LoggerService;
    };
}  // namespace cm