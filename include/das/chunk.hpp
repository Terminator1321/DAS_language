#pragma once

#include "das/opcode.hpp"
#include "das/value.hpp"

#include <vector>
#include <cstdint>

namespace das
{
    class Chunk
    {
    private:
        std::vector<std::uint8_t> code_;
        std::vector<Value> constants_;

    public:
        void write(std::uint8_t byte);
        void write_opcode(OpCode opcode);

        std::size_t add_constant(Value value);

        const std::vector<std::uint8_t> &code() const;
        const std::vector<Value> &constants() const;

        void clear();

        void write_short(std::uint16_t value);
        void patch_short(std::size_t offset, std::uint16_t value);
        std::size_t code_size() const;
    };
}
