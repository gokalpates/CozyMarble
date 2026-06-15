#pragma once

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>

namespace cm
{
    namespace BroadPhaseLayers
    {
        inline constexpr JPH::BroadPhaseLayer NonMoving(0);
        inline constexpr JPH::BroadPhaseLayer Moving(1);
        inline constexpr JPH::uint NumberOfLayers(2);
    }  // namespace BroadPhaseLayers
}  // namespace cm