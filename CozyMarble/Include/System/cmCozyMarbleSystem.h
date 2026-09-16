#pragma once

#include <Core/gceISystem.h>
#include <Core/gceServices.h>

#include "Core/cmGameServices.h"

namespace cm
{
    class CozyMarbleSystem : public gce::ISystem
    {
        public:
            CozyMarbleSystem(gce::Services& coreServices, GameServices& gameServices);
            ~CozyMarbleSystem() override;

            void Initialize() override;
            void Update() override;
            void Shutdown() override;

        private:
            void RegisterSceneSystems();

            gce::Services& m_CoreServices;
            GameServices& m_GameServices;
            gce::SystemService& m_SystemService;
    };
}  // namespace cm
