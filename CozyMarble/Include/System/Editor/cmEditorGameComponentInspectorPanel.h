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
            void RenderSphereShapeComponentPanel(entt::registry& registry, entt::entity selectedEntity);
            void RenderBoxShapeComponentPanel(entt::registry& registry, entt::entity selectedEntity);
            void RenderRigidbodyComponentPanel(entt::registry& registry, entt::entity selectedEntity);
            void RenderComponentPanels(entt::registry& registry, entt::entity selectedEntity);
            void RenderWindowContextMenu(entt::registry& registry, entt::entity selectedEntity);
            void RenderAddComponentMenu(entt::registry& registry, entt::entity selectedEntity);
            void RenderRemoveComponentMenu(entt::registry& registry, entt::entity selectedEntity);

            gce::SceneService& m_SceneService;
    };
}  // namespace cm
