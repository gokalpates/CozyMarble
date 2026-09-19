#include "Physics/cmPhysicsService.h"

#include <cstdarg>

#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>

namespace cm
{
    namespace
    {
        gce::LoggerService* JoltImplementationLoggerService = nullptr;

        static void JoltTraceImplementation(const char* format, ...)
        {
            if (JoltImplementationLoggerService)
            {
                va_list list;
                va_start(list, format);
                char buffer[1024];
                vsnprintf(buffer, sizeof(buffer), format, list);
                va_end(list);

                JoltImplementationLoggerService->Info("{}", buffer);
            }
        }

#ifdef JPH_ENABLE_ASSERTS
        static bool JoltAssertFailedImplementation(const char* inExpression,
                                                   const char* inMessage,
                                                   const char* inFile,
                                                   uint32_t inLine)
        {
            if (JoltImplementationLoggerService)
            {
                const char* message = inMessage ? inMessage : "No additional message";
                JoltImplementationLoggerService->Info("{} ({}) in {}:{}", inExpression, message, inFile, inLine);
            }

            return true;
        };
#endif  // JPH_ENABLE_ASSERTS

    }  // namespace

    PhysicsService::PhysicsService(gce::Services& services)
        : m_LoggerService(services.GetLoggerService()), m_DebugDrawService(services.GetDebugDrawService())
    {
    }

    void PhysicsService::Initialize()
    {
        JPH::RegisterDefaultAllocator();

        JoltImplementationLoggerService = &m_LoggerService;
        JPH::Trace = &JoltTraceImplementation;
        JPH_IF_ENABLE_ASSERTS(JPH::AssertFailed = JoltAssertFailedImplementation;)

        JPH::Factory::sInstance = new JPH::Factory();
        JPH::RegisterTypes();

        constexpr uint32_t eightMegaBytes = 8 * 1024 * 1024;
        m_TemporaryAllocator = std::make_unique<JPH::TempAllocatorImplWithMallocFallback>(eightMegaBytes);
        m_JobSystem = std::make_unique<JPH::JobSystemThreadPool>(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers,
                                                                 std::thread::hardware_concurrency() - 1);

        constexpr uint32_t maxBodies = 65536;
        constexpr uint32_t numBodyMutexes = 0;
        constexpr uint32_t maxBodyPairs = 65536;
        constexpr uint32_t maxContactConstraints = 10240;

        m_PhysicsSystem = std::make_unique<JPH::PhysicsSystem>();
        m_PhysicsSystem->Init(maxBodies, numBodyMutexes, maxBodyPairs, maxContactConstraints, m_BroadPhaseLayerInterface,
                              m_ObjectVsBroadPhaseLayerFilter, m_ObjectLayerPairFilter);

        m_PhysicsSystem->SetBodyActivationListener(&m_BodyActivationListener);
        m_PhysicsSystem->SetContactListener(&m_ContactListener);
        m_PhysicsDebugRenderer = std::make_unique<PhysicsDebugRenderer>(m_DebugDrawService);

        m_LoggerService.Info("Physics service has initialized.");
    }

    void PhysicsService::Shutdown()
    {
        JPH::UnregisterTypes();
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance = nullptr;

        m_LoggerService.Info("Physics service has shutdown.");
    }

    void PhysicsService::UpdateCameraPosition(const glm::dvec3& cameraPosition)
    {
        // This is called every frame to update the camera position for the physics debug renderer.
        // It is used to determine the correct level of detail (LOD) for rendering the debug information.

        if (m_PhysicsDebugRenderer)
        {
            m_PhysicsDebugRenderer->SetCameraPos(JPH::RVec3(cameraPosition.x, cameraPosition.y, cameraPosition.z));
        }
    }

    void PhysicsService::Step(double deltaTimeInSeconds)
    {
        constexpr int cCollisionSteps = 1;
        m_PhysicsSystem->Update(static_cast<float>(deltaTimeInSeconds), cCollisionSteps, m_TemporaryAllocator.get(),
                                m_JobSystem.get());
    }

    JPH::PhysicsSystem& PhysicsService::GetPhysicsSystem()
    {
        return *m_PhysicsSystem;
    }

}  // namespace cm