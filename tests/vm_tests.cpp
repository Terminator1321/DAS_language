
#include "das/vm.hpp"

#include <iostream>

using namespace das;

bool run_test(const char *name, Value a, Value b, OpCode operation)
{
    Chunk chunk;

    std::size_t first = chunk.add_constant(std::move(a));
    std::size_t second = chunk.add_constant(std::move(b));

    chunk.write_opcode(OpCode::CONSTANT);
    chunk.write(static_cast<std::uint8_t>(first));
    chunk.write_opcode(OpCode::CONSTANT);
    chunk.write(static_cast<std::uint8_t>(second));
    chunk.write_opcode(operation);
    chunk.write_opcode(OpCode::PRINT);
    chunk.write_opcode(OpCode::HALT);

    VM vm;
    std::cout << name << ": ";
    return vm.run(chunk) == VMResult::OK;
}

bool test_local_variables()
{
    Chunk chunk;

    // ex age = 20;
    chunk.add_constant(Value(20LL));
    chunk.write_opcode(OpCode::CONSTANT);
    chunk.write(0);
    chunk.write_opcode(OpCode::DEFINE_LOCAL);
    chunk.write(0);

    // yap age;
    chunk.write_opcode(OpCode::GET_LOCAL);
    chunk.write(0);
    chunk.write_opcode(OpCode::PRINT);

    // ex bonus = 5;
    chunk.add_constant(Value(5LL));
    chunk.write_opcode(OpCode::CONSTANT);
    chunk.write(1);

    chunk.write_opcode(OpCode::DEFINE_LOCAL);
    chunk.write(1);

    // yap bonus;
    chunk.write_opcode(OpCode::GET_LOCAL);
    chunk.write(1);
    chunk.write_opcode(OpCode::PRINT);
    chunk.write_opcode(OpCode::HALT);

    VM vm;
    return vm.run(chunk) == VMResult::OK;
}

bool test_local_assignment()
{
    Chunk chunk;

    // ex age = 20;
    chunk.add_constant(Value(20LL));
    chunk.write_opcode(OpCode::CONSTANT);
    chunk.write(0);
    chunk.write_opcode(OpCode::DEFINE_LOCAL);
    chunk.write(0);

    // age = 30;
    chunk.add_constant(Value(30LL));
    chunk.write_opcode(OpCode::CONSTANT);
    chunk.write(1);
    chunk.write_opcode(OpCode::SET_LOCAL);
    chunk.write(0);

    // Remove assignment expression result.
    chunk.write_opcode(OpCode::POP);

    // yap age;
    chunk.write_opcode(OpCode::GET_LOCAL);
    chunk.write(0);
    chunk.write_opcode(OpCode::PRINT);
    chunk.write_opcode(OpCode::HALT);

    VM vm;
    return vm.run(chunk) == VMResult::OK;
}

int main()
{
    run_test("Addition", Value(10LL), Value(20LL), OpCode::ADD);
    run_test("Subtraction", Value(30LL), Value(10LL), OpCode::SUBTRACT);
    run_test("Multiplication", Value(5LL), Value(6LL), OpCode::MULTIPLY);
    run_test("Division", Value(20LL), Value(4LL), OpCode::DIVIDE);
    run_test("Modulo", Value(17LL), Value(5LL), OpCode::MODULO);
    run_test("Equality", Value(10LL), Value(10LL), OpCode::EQUAL);
    run_test("Greater", Value(20LL), Value(10LL), OpCode::GREATER);
    run_test("Less", Value(5LL), Value(10LL), OpCode::LESS);

    std::cout << "\nLocal variable tests:\n";

    if (test_local_variables())
        std::cout << "[PASS] Local variable creation and retrieval\n";
    else
        std::cout << "[FAIL] Local variable creation and retrieval\n";

    if (test_local_assignment())
        std::cout << "[PASS] Local variable assignment\n";
    else
        std::cout << "[FAIL] Local variable assignment\n";
    return 0;
}
