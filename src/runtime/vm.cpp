#include "das/vm.hpp"
#include <iostream>
#include <cmath>
#include <type_traits>
#include <utility>
#include <variant>
#include <climits>

namespace das
{
    void VM::push(Value value)
    {
        stack_.push_back(std::move(value));
    }

    Value VM::pop()
    {
        Value value = std::move(stack_.back());
        stack_.pop_back();
        return value;
    }

    const Value &VM::peek() const
    {
        return stack_.back();
    }

    bool VM::execute_binary_operation(OpCode opcode)
    {
        if (stack_.size() < 2)
        {
            std::cerr << "Runtime Error: Stack underflow.\n";
            return false;
        }

        Value right = pop();
        Value left = pop();

        if (opcode == OpCode::EQUAL || opcode == OpCode::NOT_EQUAL)
        {
            bool equal = false;

            if (left.data.index() == right.data.index())
            {
                equal = (left.data == right.data);
            }
            else
            {
                bool left_numeric = std::holds_alternative<long long>(left.data) || std::holds_alternative<double>(left.data);
                bool right_numeric = std::holds_alternative<long long>(right.data) || std::holds_alternative<double>(right.data);

                if (left_numeric && right_numeric)
                {
                    auto number = [](const Value &value) -> double
                    {
                        if (std::holds_alternative<long long>(value.data))
                            return static_cast<double>(std::get<long long>(value.data));
                        return std::get<double>(value.data);
                    };
                    equal = number(left) == number(right);
                }
            }
            push(Value(opcode == OpCode::EQUAL ? equal : !equal));
            return true;
        }

        bool left_int = std::holds_alternative<long long>(left.data);
        bool right_int = std::holds_alternative<long long>(right.data);
        bool left_float = std::holds_alternative<double>(left.data);
        bool right_float = std::holds_alternative<double>(right.data);

        if (!(left_int || left_float) || !(right_int || right_float))
        {
            std::cerr << "Runtime Error: Numeric operands required.\n";
            return false;
        }

        double a = left_int ? static_cast<double>(std::get<long long>(left.data)) : std::get<double>(left.data);

        double b = right_int ? static_cast<double>(std::get<long long>(right.data)) : std::get<double>(right.data);

        // Comparison instructions
        switch (opcode)
        {
        case OpCode::GREATER:
            push(Value(a > b));
            return true;

        case OpCode::GREATER_EQUAL:
            push(Value(a >= b));
            return true;

        case OpCode::LESS:
            push(Value(a < b));
            return true;

        case OpCode::LESS_EQUAL:
            push(Value(a <= b));
            return true;

        default:
            break;
        }

        if (opcode == OpCode::MODULO)
        {
            if (!left_int || !right_int)
            {
                std::cerr << "Runtime Error: Modulo requires integers.\n";
                return false;
            }

            long long x = std::get<long long>(left.data);
            long long y = std::get<long long>(right.data);

            if (y == 0)
            {
                std::cerr << "Runtime Error: Modulo by zero.\n";
                return false;
            }

            if (x == LLONG_MIN && y == -1)
            {
                push(Value(0LL));
                return true;
            }

            push(Value(x % y));
            return true;
        }

        if (left_int && right_int)
        {
            long long x = std::get<long long>(left.data);
            long long y = std::get<long long>(right.data);

            switch (opcode)
            {
            case OpCode::ADD:
                push(Value(x + y));
                return true;

            case OpCode::SUBTRACT:
                push(Value(x - y));
                return true;

            case OpCode::MULTIPLY:
                push(Value(x * y));
                return true;

            case OpCode::DIVIDE:
                if (y == 0)
                {
                    std::cerr << "Runtime Error: Division by zero.\n";
                    return false;
                }

                if (x == LLONG_MIN && y == -1)
                {
                    std::cerr << "Runtime Error: Integer overflow.\n";
                    return false;
                }

                push(Value(x / y));
                return true;

            default:
                break;
            }
        }

        switch (opcode)
        {
        case OpCode::ADD:
            push(Value(a + b));
            return true;

        case OpCode::SUBTRACT:
            push(Value(a - b));
            return true;

        case OpCode::MULTIPLY:
            push(Value(a * b));
            return true;

        case OpCode::DIVIDE:
            if (b == 0.0)
            {
                std::cerr << "Runtime Error: Division by zero.\n";
                return false;
            }

            push(Value(a / b));
            return true;

        default:
            std::cerr << "Runtime Error: Invalid binary operation.\n";
            return false;
        }
    }

    VM::StepResult VM::execute_instruction()
    {
        const auto &code = chunk_->code();

        if (instruction_pointer_ >= code.size())
        {
            std::cerr << "Runtime Error: Instruction pointer out of range.\n";
            return StepResult::ERROR;
        }

        OpCode opcode = static_cast<OpCode>(code[instruction_pointer_++]);

        switch (opcode)
        {
        case OpCode::CONSTANT:
        {
            if (instruction_pointer_ >= code.size())
            {
                std::cerr << "Runtime Error: Missing constant index.\n";
                return StepResult::ERROR;
            }

            std::uint8_t index = code[instruction_pointer_++];

            if (index >= chunk_->constants().size())
            {
                std::cerr << "Runtime Error: Invalid constant index.\n";
                return StepResult::ERROR;
            }

            push(chunk_->constants()[index]);
            return StepResult::CONTINUE;
        }

        case OpCode::ADD:
        case OpCode::SUBTRACT:
        case OpCode::MULTIPLY:
        case OpCode::DIVIDE:
        case OpCode::MODULO:
        case OpCode::EQUAL:
        case OpCode::NOT_EQUAL:
        case OpCode::GREATER:
        case OpCode::GREATER_EQUAL:
        case OpCode::LESS:
        case OpCode::LESS_EQUAL:
            return execute_binary_operation(opcode) ? StepResult::CONTINUE : StepResult::ERROR;

        case OpCode::NEGATE:
        {
            if (stack_.empty())
            {
                std::cerr << "Runtime Error: Stack underflow.\n";
                return StepResult::ERROR;
            }

            Value value = pop();

            if (std::holds_alternative<long long>(value.data))
                push(Value(-std::get<long long>(value.data)));
            else if (std::holds_alternative<double>(value.data))
                push(Value(-std::get<double>(value.data)));
            else
            {
                std::cerr << "Runtime Error: Numeric value required.\n";
                return StepResult::ERROR;
            }

            return StepResult::CONTINUE;
        }

        case OpCode::POP:
            if (stack_.empty())
            {
                std::cerr << "Runtime Error: Stack underflow.\n";
                return StepResult::ERROR;
            }

            pop();
            return StepResult::CONTINUE;

        case OpCode::PRINT:
            if (stack_.empty())
            {
                std::cerr << "Runtime Error: Stack underflow.\n";
                return StepResult::ERROR;
            }

            std::cout << value_to_string(pop()) << '\n';
            return StepResult::CONTINUE;

            // Unconditional forward jump.
        case OpCode::JUMP:
        {
            if (instruction_pointer_ + 1 >= code.size())
            {
                std::cerr << "Runtime Error: Invalid jump instruction.\n";
                return StepResult::ERROR;
            }

            std::uint16_t offset = (static_cast<std::uint16_t>(code[instruction_pointer_]) << 8) | code[instruction_pointer_ + 1];
            instruction_pointer_ += 2;

            if (offset > code.size() - instruction_pointer_)
            {
                std::cerr << "Runtime Error: Jump target out of range.\n";
                return StepResult::ERROR;
            }

            instruction_pointer_ += offset;
            return StepResult::CONTINUE;
        }

        // Conditional forward jump.
        case OpCode::JUMP_IF_FALSE:
        {
            if (instruction_pointer_ + 1 >= code.size())
            {
                std::cerr << "Runtime Error: Invalid conditional jump.\n";
                return StepResult::ERROR;
            }

            if (stack_.empty())
            {
                std::cerr << "Runtime Error: Missing condition value.\n";
                return StepResult::ERROR;
            }

            std::uint16_t offset = (static_cast<std::uint16_t>(code[instruction_pointer_]) << 8) | code[instruction_pointer_ + 1];
            instruction_pointer_ += 2;

            if (!std::holds_alternative<bool>(peek().data))
            {
                std::cerr << "Runtime Error: Condition must be boolean.\n";
                return StepResult::ERROR;
            }

            bool condition = std::get<bool>(peek().data);

            if (!condition)
            {
                if (offset > code.size() - instruction_pointer_)
                {
                    std::cerr << "Runtime Error: Jump target out of range.\n";
                    return StepResult::ERROR;
                }
                instruction_pointer_ += offset;
            }
            return StepResult::CONTINUE;
        }

        // Backward jump.
        case OpCode::LOOP:
        {
            if (instruction_pointer_ + 1 >= code.size())
            {
                std::cerr << "Runtime Error: Invalid loop instruction.\n";
                return StepResult::ERROR;
            }

            std::uint16_t offset = (static_cast<std::uint16_t>(code[instruction_pointer_]) << 8) | code[instruction_pointer_ + 1];
            instruction_pointer_ += 2;

            if (offset > instruction_pointer_)
            {
                std::cerr << "Runtime Error: Loop target out of range.\n";
                return StepResult::ERROR;
            }
            instruction_pointer_ -= offset;
            return StepResult::CONTINUE;
        }

        case OpCode::CALL:
        {
            // CALL requires a 2-byte address and 1-byte argument count.
            if (instruction_pointer_ + 2 >= code.size())
            {
                std::cerr << "Runtime Error: Invalid CALL instruction.\n";
                return StepResult::ERROR;
            }

            std::uint16_t address = (static_cast<std::uint16_t>(code[instruction_pointer_]) << 8) | code[instruction_pointer_ + 1];
            instruction_pointer_ += 2;
            std::uint8_t argument_count = code[instruction_pointer_++];

            if (stack_.size() < argument_count)
            {
                std::cerr << "Runtime Error: Not enough arguments on stack.\n";
                return StepResult::ERROR;
            }

            if (call_frames_.size() >= MAX_CALL_DEPTH)
            {
                std::cerr << "Runtime Error: Maximum call depth exceeded.\n";
                return StepResult::ERROR;
            }

            if (address >= code.size())
            {
                std::cerr << "Runtime Error: Invalid function address.\n";
                return StepResult::ERROR;
            }

            std::size_t base_slot = stack_.size() - argument_count;
            call_frames_.push_back({instruction_pointer_, base_slot, current_frame_base_});
            current_frame_base_ = base_slot;
            instruction_pointer_ = address;
            return StepResult::CONTINUE;
        }

        case OpCode::RETURN:
        {
            if (call_frames_.empty())
            {
                std::cerr << "Runtime Error: RETURN outside function.\n";
                return StepResult::ERROR;
            }

            if (stack_.empty())
            {
                std::cerr << "Runtime Error: Missing return value.\n";
                return StepResult::ERROR;
            }

            Value return_value = pop();
            CallFrame frame = call_frames_.back();
            call_frames_.pop_back();

            // Remove arguments, function locals and temporary values.
            stack_.resize(frame.base_slot);

            // Leave the returned value for the caller.
            push(std::move(return_value));
            current_frame_base_ = frame.caller_base_slot;
            instruction_pointer_ = frame.return_address;
            return StepResult::CONTINUE;
        }

        case OpCode::HALT:
            return StepResult::HALT;

            // Define a local variable.

        case OpCode::DEFINE_LOCAL:
        {
            if (instruction_pointer_ >= code.size())
            {
                std::cerr << "Runtime Error: Missing local slot index.\n";
                return StepResult::ERROR;
            }

            std::uint8_t slot = code[instruction_pointer_++];
            std::size_t absolute_slot = current_frame_base_ + slot;

            if (stack_.empty() || absolute_slot != stack_.size() - 1)
            {
                std::cerr << "Runtime Error: Invalid local variable definition.\n";
                return StepResult::ERROR;
            }

            return StepResult::CONTINUE;
        }

        // Read a local variable.
        case OpCode::GET_LOCAL:
        {
            if (instruction_pointer_ >= code.size())
            {
                std::cerr << "Runtime Error: Missing local slot index.\n";
                return StepResult::ERROR;
            }

            std::uint8_t slot = code[instruction_pointer_++];
            std::size_t absolute_slot = current_frame_base_ + slot;

            if (absolute_slot >= stack_.size())
            {
                std::cerr << "Runtime Error: Invalid local variable access.\n";
                return StepResult::ERROR;
            }

            push(stack_[absolute_slot]);
            return StepResult::CONTINUE;
        }

        // Assign a local variable.
        case OpCode::SET_LOCAL:
        {
            if (instruction_pointer_ >= code.size())
            {
                std::cerr << "Runtime Error: Missing local slot index.\n";
                return StepResult::ERROR;
            }

            std::uint8_t slot = code[instruction_pointer_++];
            std::size_t absolute_slot = current_frame_base_ + slot;

            if (stack_.empty() || absolute_slot >= stack_.size())
            {
                std::cerr << "Runtime Error: Invalid local variable assignment.\n";
                return StepResult::ERROR;
            }

            stack_[absolute_slot] = peek();
            return StepResult::CONTINUE;
        }

        default:
            std::cerr << "Runtime Error: Unknown opcode.\n";
            return StepResult::ERROR;
        }
    }

    VMResult VM::run(const Chunk &chunk)
    {
        chunk_ = &chunk;
        instruction_pointer_ = 0;
        current_frame_base_ = 0;
        stack_.clear();
        call_frames_.clear();

        while (true)
        {
            StepResult result = execute_instruction();

            if (result == StepResult::HALT)
                return VMResult::OK;

            if (result == StepResult::ERROR)
                return VMResult::RUNTIME_ERROR;
        }
    }

}
