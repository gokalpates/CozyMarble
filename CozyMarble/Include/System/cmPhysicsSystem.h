#include <Core/gceISystem.h>
#include <Core/gceServices.h>

namespace cm
{
    class PhysicsSystem : public gce::ISystem
    {
        public:
            PhysicsSystem(gce::Services& services);
            ~PhysicsSystem() override;

            void Initialize() override;
            void Update() override;
            void Shutdown() override;

        private:
    };
}