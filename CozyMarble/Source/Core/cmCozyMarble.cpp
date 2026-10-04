#include <Core/gceEntryPoint.h>

#include <Rendering/gceDefaultRenderer.h>
#include <System/Editor/gceEditorHierarchyPanel.h>
#include <System/Editor/gceEditorComponentInspectorPanel.h>
#include <System/Editor/gceEditorCameraSystem.h>
#include <System/Editor/gceEditorStatisticsPanel.h>
#include <System/Editor/gceEditorGizmo.h>
#include <System/Editor/gceEditorMainMenuBar.h>
#include <System/Editor/gceEditorDockSpace.h>
#include <System/Editor/gceEditorMousePicking.h>
#include <System/Editor/gceEditorDemoWindow.h>
#include <System/Common/gceTransformSystem.h>
#include <System/Common/gceDefaultResourceLoaderSystem.h>
#include <System/Common/gceSimulationControllerSystem.h>
#include <System/Common/gceViewRelativeTransformSystem.h>
#include <System/Common/gceSimulationExitSystem.h>

#include "Core/cmGameServices.h"
#include "System/cmPhysicsSystem.h"
#include "System/cmCozyMarbleSystem.h"
#include "System/Editor/cmEditorGameComponentInspectorPanel.h"

namespace cm
{
    class CozyMarble final : public gce::Application
    {
        public:
            CozyMarble(gce::Services& services) : gce::Application(services), m_CoreServices(services), m_GameServices(services)
            {
                m_GameServices.Initialize();
            }

            ~CozyMarble() override
            {
                m_GameServices.Shutdown();
            }

        protected:
            void ComposeApplication() override
            {
                constexpr auto runInIdle = gce::SimulationState::Idle;
                constexpr auto runInRunning = gce::SimulationState::Running;
                constexpr auto runInBoth = gce::SimulationState::Idle | gce::SimulationState::Running;

                AddSystem(std::make_unique<gce::DefaultResourceLoaderSystem>(m_CoreServices), runInBoth);
                AddSystem(std::make_unique<gce::SimulationControllerSystem>(m_CoreServices), runInBoth);

                AddSystem(std::make_unique<gce::EditorDockSpace>(), runInIdle);
                AddSystem(std::make_unique<gce::EditorMainMenuBar>(m_CoreServices), runInIdle);
                AddSystem(std::make_unique<gce::EditorCameraSystem>(m_CoreServices), runInIdle);
                AddSystem(std::make_unique<gce::EditorHierarchyPanel>(m_CoreServices), runInIdle);
                AddSystem(std::make_unique<gce::EditorComponentInspectorPanel>(m_CoreServices), runInIdle);
                AddSystem(std::make_unique<gce::EditorMousePicking>(m_CoreServices), runInIdle);
                AddSystem(std::make_unique<gce::EditorGizmo>(m_CoreServices), runInIdle);
                AddSystem(std::make_unique<gce::EditorStatisticsPanel>(m_CoreServices), runInIdle);
                AddSystem(std::make_unique<gce::EditorDemoWindow>(), runInIdle);

                AddSystem(std::make_unique<CozyMarbleSystem>(m_CoreServices, m_GameServices), runInBoth);

                AddSystem(std::make_unique<EditorGameComponentInspectorPanel>(m_CoreServices, m_GameServices), runInIdle);
                AddSystem(std::make_unique<PhysicsSystem>(m_CoreServices, m_GameServices), runInBoth);

                AddSystem(std::make_unique<gce::TransformSystem>(m_CoreServices), runInBoth);
                AddSystem(std::make_unique<gce::ViewRelativeTransformSystem>(m_CoreServices), runInBoth);
                AddSystem(std::make_unique<gce::SimulationExitSystem>(m_CoreServices), runInRunning);
            }

        private:
            gce::Services& m_CoreServices;
            GameServices m_GameServices;
    };

}  // namespace cm

void ConfigureCoreServices(gce::ServiceConfiguration& configuration)
{
    configuration.m_CoreServiceCommandLineParsing = true;
    configuration.m_WindowTitle = "Cozy Marble";
    configuration.m_WindowWidth = 2560;
    configuration.m_WindowHeight = 1440;
}

std::unique_ptr<gce::Application> CreateClientApplication(gce::Services& services)
{
    return std::make_unique<cm::CozyMarble>(services);
}