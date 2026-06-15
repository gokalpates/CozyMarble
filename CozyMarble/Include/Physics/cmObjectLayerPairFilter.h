#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>

#include "Physics/cmObjectLayers.h"

namespace cm
{
    class ObjectLayersPairFilter final : public JPH::ObjectLayerPairFilter
    {
        public:
            virtual bool ShouldCollide(JPH::ObjectLayer object0, JPH::ObjectLayer object1) const override
            {
                switch (object0)
                {
                    case ObjectLayers::NonMoving:
                        return object1 == ObjectLayers::Moving;
                    case ObjectLayers::Moving:
                        return true;
                    default:
                        JPH_ASSERT(false);
                        return false;
                }
            }
    };
}  // namespace cm