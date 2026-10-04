#pragma once

#include <optional>
#include <string_view>

namespace cm
{
    enum class MotionType
    {
        Static,
        Kinematic,
        Dynamic
    };

    inline const char* MotionTypeToString(MotionType motionType)
    {
        switch (motionType)
        {
            case MotionType::Static:
                return "Static";
            case MotionType::Kinematic:
                return "Kinematic";
            case MotionType::Dynamic:
                return "Dynamic";
        }

        return "Dynamic";
    }

    inline std::optional<MotionType> MotionTypeFromString(std::string_view motionType)
    {
        if (motionType == "Static")
        {
            return MotionType::Static;
        }

        if (motionType == "Kinematic")
        {
            return MotionType::Kinematic;
        }

        if (motionType == "Dynamic")
        {
            return MotionType::Dynamic;
        }

        return std::nullopt;
    }
}  // namespace cm
