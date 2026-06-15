#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>

namespace cm
{
    namespace ObjectLayers
    {
        inline constexpr JPH::ObjectLayer NonMoving = 0;
        inline constexpr JPH::ObjectLayer Moving = 1;
        inline constexpr JPH::ObjectLayer NumberOfLayers = 2;
    }  // namespace ObjectLayer
}  // namespace cm