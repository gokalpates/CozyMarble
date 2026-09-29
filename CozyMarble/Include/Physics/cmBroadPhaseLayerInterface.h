#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>

#include "Physics/cmBroadPhaseLayers.h"
#include "Physics/cmObjectLayers.h"

namespace cm
{
    class BroadPhaseLayerInterface final : public JPH::BroadPhaseLayerInterface
    {
        public:
            BroadPhaseLayerInterface()
            {
                m_ObjectToBroadPhase[ObjectLayers::NonMoving] = BroadPhaseLayers::NonMoving;
                m_ObjectToBroadPhase[ObjectLayers::Moving] = BroadPhaseLayers::Moving;
            }

            virtual JPH::uint GetNumBroadPhaseLayers() const override
            {
                return BroadPhaseLayers::NumberOfLayers;
            }

            virtual JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override
            {
                JPH_ASSERT(inLayer < ObjectLayers::NumberOfLayers);
                return m_ObjectToBroadPhase[inLayer];
            }

#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
            virtual const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override
            {
                switch (static_cast<JPH::BroadPhaseLayer::Type>(inLayer))
                {
                    case static_cast<JPH::BroadPhaseLayer::Type>(BroadPhaseLayers::NonMoving):
                        return "NonMoving";
                    case static_cast<JPH::BroadPhaseLayer::Type>(BroadPhaseLayers::Moving):
                        return "Moving";
                    default:
                        JPH_ASSERT(false);
                        return "INVALID";
                }
            }
#endif  // JPH_EXTERNAL_PROFILE || JPH_PROFILE_ENABLED

        private:
            JPH::BroadPhaseLayer m_ObjectToBroadPhase[ObjectLayers::NumberOfLayers];
    };
}  // namespace cm