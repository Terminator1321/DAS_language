#pragma once
#include <cstdint>

namespace das
{
    enum class ObjectType : std::uint8_t
    {
        STRING,
        ARRAY,
        MAP,
        INSTANCE
    };
}
