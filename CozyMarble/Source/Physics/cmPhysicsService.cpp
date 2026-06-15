#include "Physics/cmPhysicsService.h"

#include <cstdarg>

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyActivationListener.h>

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

    PhysicsService::PhysicsService(gce::Services& services) : m_LoggerService(services.GetLoggerService())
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
        JPH::TempAllocatorImplWithMallocFallback temporaryAllocator(eightMegaBytes);

        JPH::JobSystemThreadPool jobSystem(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers,
                                           std::thread::hardware_concurrency() - 1);

        constexpr uint32_t maxBodies = 65536;
        constexpr uint32_t numBodyMutexes = 0;
        constexpr uint32_t maxBodyPairs = 65536;
        constexpr uint32_t maxContactConstraints = 10240;
    }
    void PhysicsService::Shutdown()
    {
    }
}  // namespace cm