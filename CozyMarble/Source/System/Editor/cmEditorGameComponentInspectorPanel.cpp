#include "System/Editor/cmEditorGameComponentInspectorPanel.h"

#include <algorithm>

#include <imgui.h>

#include <Scene/Component/gceEditorSelectedEntityTag.h>

#include "Scene/Component/cmSphereShapeComponent.h"
#include "Scene/Component/cmBoxShapeComponent.h"

namespace cm
{
    namespace
    {
        // Jolt rejects convex shapes smaller than its default convex radius (cDefaultConvexRadius) with
        // "Invalid convex radius", so box half extents are clamped to it here rather than failing at body creation.
        constexpr float kMinimumBoxHalfExtent = 0.05f;
        constexpr float kMinimumSphereRadius = 0.01f;

        template <typename T>
        void AddComponentMenuItem(const char* label, entt::registry& registry, entt::entity entity)
        {
            const bool hasComponent = registry.all_of<T>(entity);
            if (ImGui::MenuItem(label, nullptr, false, !hasComponent))
            {
                registry.emplace<T>(entity);
            }
        }

        template <typename T>
        void RemoveComponentMenuItem(const char* label, entt::registry& registry, entt::entity entity)
        {
            const bool hasComponent = registry.all_of<T>(entity);
            if (ImGui::MenuItem(label, nullptr, false, hasComponent))
            {
                registry.erase<T>(entity);
            }
        }
    }  // namespace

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
            else
            {
                RenderComponentPanels(registry, selectedEntity);
                RenderWindowContextMenu(registry, selectedEntity);
            }
        }
        ImGui::End();
    }

    void EditorGameComponentInspectorPanel::Shutdown()
    {
    }

    void EditorGameComponentInspectorPanel::RenderSphereShapeComponentPanel(entt::registry& registry,
                                                                            entt::entity selectedEntity)
    {
        if (ImGui::CollapsingHeader("Sphere Shape Component"))
        {
            auto& component = registry.get<SphereShapeComponent>(selectedEntity);

            ImGui::PushID("Sphere Shape Component");

            if (ImGui::InputFloat("Radius", &component.m_Radius))
            {
                component.m_Radius = std::max(component.m_Radius, kMinimumSphereRadius);
            }

            ImGui::PopID();
        }
    }

    void EditorGameComponentInspectorPanel::RenderBoxShapeComponentPanel(entt::registry& registry, entt::entity selectedEntity)
    {
        if (ImGui::CollapsingHeader("Box Shape Component"))
        {
            auto& component = registry.get<BoxShapeComponent>(selectedEntity);

            ImGui::PushID("Box Shape Component");

            if (ImGui::InputFloat3("Half extents", &component.m_HalfExtents[0]))
            {
                component.m_HalfExtents = glm::max(component.m_HalfExtents, glm::vec3(kMinimumBoxHalfExtent));
            }

            ImGui::PopID();
        }
    }

    void EditorGameComponentInspectorPanel::RenderComponentPanels(entt::registry& registry, entt::entity selectedEntity)
    {
        if (registry.all_of<SphereShapeComponent>(selectedEntity))
        {
            RenderSphereShapeComponentPanel(registry, selectedEntity);
        }

        if (registry.all_of<BoxShapeComponent>(selectedEntity))
        {
            RenderBoxShapeComponentPanel(registry, selectedEntity);
        }
    }

    void EditorGameComponentInspectorPanel::RenderWindowContextMenu(entt::registry& registry, entt::entity selectedEntity)
    {
        if (ImGui::BeginPopupContextWindow())
        {
            RenderAddComponentMenu(registry, selectedEntity);
            RenderRemoveComponentMenu(registry, selectedEntity);

            ImGui::EndPopup();
        }
    }

    void EditorGameComponentInspectorPanel::RenderAddComponentMenu(entt::registry& registry, entt::entity selectedEntity)
    {
        if (ImGui::BeginMenu("Add"))
        {
            AddComponentMenuItem<SphereShapeComponent>("Sphere Shape Component", registry, selectedEntity);
            AddComponentMenuItem<BoxShapeComponent>("Box Shape Component", registry, selectedEntity);

            ImGui::EndMenu();
        }
    }

    void EditorGameComponentInspectorPanel::RenderRemoveComponentMenu(entt::registry& registry, entt::entity selectedEntity)
    {
        if (ImGui::BeginMenu("Remove"))
        {
            RemoveComponentMenuItem<SphereShapeComponent>("Sphere Shape Component", registry, selectedEntity);
            RemoveComponentMenuItem<BoxShapeComponent>("Box Shape Component", registry, selectedEntity);

            ImGui::EndMenu();
        }
    }
}  // namespace cm
