#include "das/chunk.hpp"
#include <utility>

namespace das
{
    void Chunk::write(std::uint8_t byte)
    {
        code_.push_back(byte);
    }

    void Chunk::write_opcode(OpCode opcode)
    {
        write(static_cast<std::uint8_t>(opcode));
    }

    std::size_t Chunk::add_constant(Value value)
    {
        constants_.push_back(std::move(value));
        return constants_.size() - 1;
    }

    const std::vector<std::uint8_t> &Chunk::code() const
    {
        return code_;
    }

    const std::vector<Value> &Chunk::constants() const
    {
        return constants_;
    }

    void Chunk::clear()
    {
        code_.clear();
        constants_.clear();
    }

    void Chunk::write_short(std::uint16_t value)
    {
        write(static_cast<std::uint8_t>((value >> 8) & 0xff));
        write(static_cast<std::uint8_t>(value & 0xff));
    }

    void Chunk::patch_short(std::size_t offset, std::uint16_t value)
    {
        if (offset + 1 >= code_.size())
            return;

        code_[offset] = static_cast<std::uint8_t>((value >> 8) & 0xff);
        code_[offset + 1] = static_cast<std::uint8_t>(value & 0xff);
    }

    std::size_t Chunk::code_size() const
    {
        return code_.size();
    }
}
