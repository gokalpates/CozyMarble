#pragma once

#include <memory>

#include <Jolt/Jolt.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>

#include <Core/gceServices.h>

#include "Physics/cmBroadPhaseLayerInterface.h"
#include "Physics/cmObjectVsBroadPhaseLayerFilter.h"
#include "Physics/cmObjectLayerPairFilter.h"
#include "Physics/cmBodyActivationListener.h"
#include "Physics/cmContactListener.h"
        
namespace cm
{
    class PhysicsService
    {
        public:
            PhysicsService(gce::Services& services);
            ~PhysicsService() = default;

            void Initialize();
            void Shutdown();

        private:
            gce::LoggerService& m_LoggerService;

            std::unique_ptr<JPH::TempAllocatorImplWithMallocFallback> m_TemporaryAllocator;
            std::unique_ptr<JPH::JobSystemThreadPool> m_JobSystem;
            std::unique_ptr<JPH::PhysicsSystem> m_PhysicsSystem;

            BroadPhaseLayerInterface m_BroadPhaseLayerInterface;
            ObjectVsBroadPhaseLayerFilter m_ObjectVsBroadPhaseLayerFilter;
            ObjectLayerPairFilter m_ObjectLayerPairFilter;
            BodyActivationListener m_BodyActivationListener;
            ContactListener m_ContactListener;
    };
}  // namespace cm