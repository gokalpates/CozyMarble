#pragma once

#include <Core/gceISystem.h>
#include <Core/gceServices.h>

#include "Core/cmGameServices.h"

namespace cm
{
    class EditorGameComponentInspectorPanel : public gce::ISystem
    {
        public:
            EditorGameComponentInspectorPanel(gce::Services& coreServices, GameServices& gameServices);
            ~EditorGameComponentInspectorPanel() override;

            void Initialize() override;
            void Update() override;
            void Shutdown() override;

        private:
            gce::SceneService& m_SceneService;
    };
}  // namespace cm
