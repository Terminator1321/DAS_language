
#pragma once

#include "das/chunk.hpp"
#include <vector>
#include <cstddef>

namespace das
{
    enum class VMResult
    {
        OK,
        RUNTIME_ERROR
    };

    class VM
    {
    private:
        enum class StepResult
        {
            CONTINUE,
            HALT,
            ERROR
        };

        struct CallFrame
        {
            std::size_t return_address;
            std::size_t base_slot;
            std::size_t caller_base_slot;
        };

        const Chunk* chunk_ = nullptr;
        std::vector<Value> stack_;
        std::vector<CallFrame> call_frames_;

        std::size_t instruction_pointer_ = 0;
        std::size_t current_frame_base_ = 0;

        static constexpr std::size_t MAX_CALL_DEPTH = 1024;

    public:
        VMResult run(const Chunk& chunk);

    private:
        void push(Value value);
        Value pop();
        const Value& peek() const;

        StepResult execute_instruction();
        bool execute_binary_operation(OpCode opcode);
    };
}
