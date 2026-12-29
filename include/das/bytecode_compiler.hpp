#pragma once

#include "das/statement.hpp"
#include "das/chunk.hpp"
#include <unordered_map>
#include <optional>
#include <string>
#include <vector>
#include <cstdint>
#include <cstddef>

namespace das
{
    struct CompileError
    {
        std::string message;
        std::size_t line;
        std::size_t column;
    };

    class BytecodeCompiler
    {
    private:
        struct Local
        {
            std::string name;
            std::uint8_t slot;
            int depth;
        };

        struct LoopContext
        {
            std::size_t loop_start;
            std::size_t local_count;
            std::vector<std::size_t> break_jumps;
            std::vector<std::size_t> continue_jumps;
            bool defer_continue;
        };

        struct FunctionInfo
        {
            std::size_t address = 0;
            std::size_t parameter_count = 0;
            bool address_known = false;
        };

        struct PendingCall
        {
            std::size_t address_offset;
            std::string function_name;
            Token token;
        };

        std::unordered_map<std::string, FunctionInfo> functions_;
        std::vector<PendingCall> pending_calls_;

        Chunk *chunk_ = nullptr;
        std::vector<Local> locals_;
        std::vector<CompileError> errors_;
        std::vector<LoopContext> loop_contexts_;

        int scope_depth_ = 0;

    public:
        bool compile(const std::vector<std::unique_ptr<Stmt>> &statements, Chunk &output);
        const std::vector<CompileError> &errors() const;

    private:
        void emit_opcode(OpCode opcode);
        void emit_byte(std::uint8_t byte);
        bool emit_constant(Value value, const Token &token);

        void report_error(const Token &token, const std::string &message);

        void compile_statement(const Stmt &statement);
        void compile_expression(const Expr &expression);

        void compile_variable(const VariableStmt &statement);
        void compile_print(const PrintStmt &statement);
        void compile_expression_statement(const ExpressionStmt &statement);

        void compile_if(const IfStmt &statement);
        void compile_while(const WhileStmt &statement);
        void compile_for(const ForStmt &statement);
        void compile_block(const BlockStmt &statement);

        void compile_break();
        void compile_continue();

        void emit_loop_cleanup(std::size_t target_local_count);

        void begin_scope();
        void end_scope();

        int resolve_local(const Token &name);

        std::size_t emit_jump(OpCode opcode);
        void patch_jump(std::size_t offset);
        void emit_loop(std::size_t loop_start);

        void compile_function(const FunctionStmt &statement);
        void compile_return(const ReturnStmt &statement);
        void compile_call(const CallExpr &expression);
        void patch_function_calls();
    };
}