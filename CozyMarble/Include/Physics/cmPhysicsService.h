#pragma once

#include <memory>

#include <Jolt/Jolt.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

#include <Core/gceServices.h>

#include "Physics/cmBroadPhaseLayerInterface.h"
#include "Physics/cmObjectVsBroadPhaseLayerFilter.h"
#include "Physics/cmObjectLayerPairFilter.h"
#include "Physics/cmBodyActivationListener.h"
#include "Physics/cmContactListener.h"
#include "Physics/cmPhysicsDebugRenderer.h"

namespace cm
{
    class PhysicsService
    {
        public:
            PhysicsService(gce::Services& services);
            ~PhysicsService() = default;

            void Initialize();
            void Shutdown();

            void DebugDraw(const JPH::BodyManager::DrawSettings& drawSettings, const glm::dvec3& cameraPosition);
            void Step(double deltaTimeInSeconds);
            JPH::PhysicsSystem& GetPhysicsSystem();

            JPH::Ref<JPH::Shape> CreateSphereShape(float radius);
            JPH::Ref<JPH::Shape> CreateBoxShape(const glm::vec3& halfExtents);

            JPH::BodyID CreateBody(const JPH::BodyCreationSettings& settings);
            void DestroyBody(const JPH::BodyID& bodyId);

        private:
            gce::LoggerService& m_LoggerService;
            gce::DebugDrawService& m_DebugDrawService;

            std::unique_ptr<JPH::TempAllocatorImplWithMallocFallback> m_TemporaryAllocator;
            std::unique_ptr<JPH::JobSystemThreadPool> m_JobSystem;
            std::unique_ptr<JPH::PhysicsSystem> m_PhysicsSystem;
            std::unique_ptr<PhysicsDebugRenderer> m_PhysicsDebugRenderer;

            BroadPhaseLayerInterface m_BroadPhaseLayerInterface;
            ObjectVsBroadPhaseLayerFilter m_ObjectVsBroadPhaseLayerFilter;
            ObjectLayerPairFilter m_ObjectLayerPairFilter;
            BodyActivationListener m_BodyActivationListener;
            ContactListener m_ContactListener;
    };
}  // namespace cm