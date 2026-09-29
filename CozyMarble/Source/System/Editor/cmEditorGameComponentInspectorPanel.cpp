#include "System/Editor/cmEditorGameComponentInspectorPanel.h"

#include <imgui.h>

#include <Scene/Component/gceEditorSelectedEntityTag.h>

namespace cm
{
    EditorGameComponentInspectorPanel::EditorGameComponentInspectorPanel(gce::Services& coreServices,
                                                                         GameServices& gameServices)
        : m_SceneService(coreServices.GetSceneService())
    {
    }

    EditorGameComponentInspectorPanel::~EditorGameComponentInspectorPanel()
    {
    }

    void EditorGameComponentInspectorPanel::Initialize()
    {
    }

    void EditorGameComponentInspectorPanel::Update()
    {
        auto& activeScene = m_SceneService.GetActiveScene();

        if (ImGui::Begin("Game Component Inspector"))
        {
            auto& registry = activeScene.GetRegistry();
            auto view = registry.view<gce::EditorSelectedEntityTag>();

            entt::entity selectedEntity = view.front();
            if (selectedEntity == entt::null)
            {
                ImGui::Text("No selected entity found.");
            }
        }
        ImGui::End();
    }

    void EditorGameComponentInspectorPanel::Shutdown()
    {
    }
}  // namespace cm
