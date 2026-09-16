#pragma once

#include <Core/gceISystem.h>
#include <Core/gceServices.h>

#include "Core/cmGameServices.h"

namespace cm
{
    class SceneSystem : public gce::ISystem
    {
        public:
            SceneSystem(gce::Services& coreServices, GameServices& gameServices);
            ~SceneSystem() override;

            void Initialize() override;
            void Update() override;
            void Shutdown() override;

        private:
            gce::LoggerService& m_LoggerService;
    };
}  // namespace cm
