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
                SetRenderer(std::make_unique<gce::DefaultRenderer>(services));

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

std::unique_ptr<gce::Application> CreateClientApplication(gce::Services& services)
{
    return std::make_unique<cm::CozyMarble>(services);
}