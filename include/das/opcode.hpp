#pragma once

#include <cstdint>

namespace das
{

    enum class OpCode : std::uint8_t
    {
        CONSTANT,
        ADD,
        SUBTRACT,
        MULTIPLY,
        DIVIDE,
        MODULO,
        NEGATE,
        EQUAL,
        NOT_EQUAL,
        GREATER,
        GREATER_EQUAL,
        LESS,
        LESS_EQUAL,
        POP,
        PRINT,
        DEFINE_LOCAL,
        GET_LOCAL,
        SET_LOCAL,
        JUMP,
        JUMP_IF_FALSE,
        LOOP,
        CALL,
        RETURN,
        HALT
    };

}