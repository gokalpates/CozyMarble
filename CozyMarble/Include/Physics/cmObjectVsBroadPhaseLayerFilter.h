#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>

#include "Physics/cmObjectLayers.h"
#include "Physics/cmBroadPhaseLayers.h"

namespace cm
{
    class ObjectVsBroadPhaseLayerFilter : public JPH::ObjectVsBroadPhaseLayerFilter
    {
        public:
            virtual bool ShouldCollide(JPH::ObjectLayer objectLayer, JPH::BroadPhaseLayer broadPhaseLayer) const override
            {
                switch (objectLayer)
                {
                    case ObjectLayers::NonMoving:
                        return broadPhaseLayer == BroadPhaseLayers::Moving;
                    case ObjectLayers::Moving:
                        return true;
                    default:
                        JPH_ASSERT(false);
                        return false;
                }
            }
    };
}  // namespace cm