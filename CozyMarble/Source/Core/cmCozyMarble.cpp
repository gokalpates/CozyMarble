#include <Core/gceEntryPoint.h>

#include <Rendering/gceDefaultRenderer.h>

#include "Core/cmGameServices.h"

namespace cm
{
    class CozyMarble final : public gce::Application
    {
        public:
            CozyMarble(gce::Services& services) : gce::Application(services), m_GameServices(services)
            {
                m_GameServices.Initialize();
            }

            ~CozyMarble()
            {
                m_GameServices.Shutdown();
            }

        private:
            GameServices m_GameServices;
    };

}  // namespace cm

void ConfigureCoreServices(gce::ServiceConfiguration& configuration)
{
    configuration.m_CoreServiceCommandLineParsing = true;
}

std::unique_ptr<gce::Application> CreateClientApplication(gce::Services& services)
{
    return std::make_unique<cm::CozyMarble>(services);
}