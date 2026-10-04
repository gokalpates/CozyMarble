#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>

#include "Physics/cmMotionType.h"

namespace cm
{
    namespace ObjectLayers
    {
        inline constexpr JPH::ObjectLayer NonMoving = 0;
        inline constexpr JPH::ObjectLayer Moving = 1;
        inline constexpr JPH::ObjectLayer NumberOfLayers = 2;
    }  // namespace ObjectLayers

    inline JPH::ObjectLayer GetObjectLayer(MotionType motionType)
    {
        return motionType == MotionType::Static ? ObjectLayers::NonMoving : ObjectLayers::Moving;
    }
}  // namespace cm