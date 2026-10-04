#include "Physics/cmPhysicsService.h"

#include <cstdarg>

#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/EActivation.h>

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
        m_PhysicsDebugRenderer.reset();
        m_PhysicsSystem.reset();
        m_JobSystem.reset();
        m_TemporaryAllocator.reset();

        JPH::UnregisterTypes();
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance = nullptr;

        m_LoggerService.Info("Physics service has shutdown.");
    }

    void PhysicsService::DebugDraw(const JPH::BodyManager::DrawSettings& drawSettings, const glm::dvec3& cameraPosition)
    {
        if (!m_PhysicsDebugRenderer)
        {
            m_LoggerService.Warning("Physics debug renderer is not available, skipping physics debug draw.");
            return;
        }

        m_PhysicsDebugRenderer->SetCameraPos(JPH::RVec3(cameraPosition.x, cameraPosition.y, cameraPosition.z));
        m_PhysicsSystem->DrawBodies(drawSettings, m_PhysicsDebugRenderer.get());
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

    JPH::Ref<JPH::Shape> PhysicsService::CreateSphereShape(float radius)
    {
        JPH::SphereShapeSettings settings(radius);
        JPH::ShapeSettings::ShapeResult result = settings.Create();
        if (result.HasError())
        {
            m_LoggerService.Error("Sphere shape with radius {} could not be created. Error was: {}.", radius,
                                  result.GetError().c_str());
            return nullptr;
        }

        return result.Get();
    }

    JPH::Ref<JPH::Shape> PhysicsService::CreateBoxShape(const glm::vec3& halfExtents)
    {
        JPH::BoxShapeSettings settings(JPH::Vec3(halfExtents.x, halfExtents.y, halfExtents.z));
        JPH::ShapeSettings::ShapeResult result = settings.Create();
        if (result.HasError())
        {
            m_LoggerService.Error("Box shape with half extents ({}, {}, {}) could not be created. Error was: {}.",
                                  halfExtents.x, halfExtents.y, halfExtents.z, result.GetError().c_str());
            return nullptr;
        }

        return result.Get();
    }

    JPH::BodyID PhysicsService::CreateBody(const JPH::BodyCreationSettings& settings)
    {
        JPH::BodyInterface& bodyInterface = m_PhysicsSystem->GetBodyInterface();

        JPH::EActivation activation =
            settings.mMotionType == JPH::EMotionType::Static ? JPH::EActivation::DontActivate : JPH::EActivation::Activate;

        JPH::BodyID bodyId = bodyInterface.CreateAndAddBody(settings, activation);
        if (bodyId.IsInvalid())
        {
            m_LoggerService.Error("Body could not be created, the physics system is out of bodies.");
        }

        return bodyId;
    }

    void PhysicsService::DestroyBody(const JPH::BodyID& bodyId)
    {
        JPH::BodyInterface& bodyInterface = m_PhysicsSystem->GetBodyInterface();

        bodyInterface.RemoveBody(bodyId);
        bodyInterface.DestroyBody(bodyId);
    }

}  // namespace cm