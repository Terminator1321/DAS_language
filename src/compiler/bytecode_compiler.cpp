#include "das/bytecode_compiler.hpp"

#include <type_traits>
#include <utility>

namespace das
{
    bool BytecodeCompiler::compile(const std::vector<std::unique_ptr<Stmt>> &statements, Chunk &output)
    {
        output.clear();
        locals_.clear();
        errors_.clear();
        loop_contexts_.clear();
        functions_.clear();
        pending_calls_.clear();
        scope_depth_ = 0;
        chunk_ = &output;

        // Pass 1: Register all top-level functions.
        for (const auto &statement : statements)
        {
            const auto *function = dynamic_cast<const FunctionStmt *>(statement.get());

            if (!function)
                continue;

            const std::string &name = function->name.lexeme;

            if (functions_.count(name))
            {
                report_error(function->name, "Function already declared: " + name);
                continue;
            }

            if (function->parameters.size() > 255)
            {
                report_error(function->name, "Maximum of 255 function parameters exceeded.");
                continue;
            }

            functions_[name] = {0,function->parameters.size(),false};
        }

        // Skip function bodies during normal program execution.
        std::size_t main_jump = emit_jump(OpCode::JUMP);

        // Pass 2: Compile function bodies.
        for (const auto &statement : statements)
        {
            if (const auto *function = dynamic_cast<const FunctionStmt *>(statement.get()))
            {
                auto it = functions_.find(function->name.lexeme);
                if (it != functions_.end() && !it->second.address_known)
                {
                    compile_function(*function);
                }
            }
        }

        // Main program starts here.
        patch_jump(main_jump);

        // Pass 3: Compile ordinary statements.
        for (const auto &statement : statements)
        {
            if (!statement ||
                dynamic_cast<const FunctionStmt *>(statement.get()))
                continue;

            compile_statement(*statement);
        }

        emit_opcode(OpCode::HALT);
        // Resolve forward and recursive function calls.
        patch_function_calls();
        chunk_ = nullptr;
        return errors_.empty();
    }

    const std::vector<CompileError> &BytecodeCompiler::errors() const
    {
        return errors_;
    }

    void BytecodeCompiler::emit_opcode(OpCode opcode)
    {
        chunk_->write_opcode(opcode);
    }

    void BytecodeCompiler::emit_byte(std::uint8_t byte)
    {
        chunk_->write(byte);
    }

    bool BytecodeCompiler::emit_constant(Value value, const Token &token)
    {
        std::size_t index = chunk_->add_constant(std::move(value));

        if (index > 255)
        {
            report_error(token, "Constant pool limit exceeded (256 constants).");
            return false;
        }

        emit_opcode(OpCode::CONSTANT);
        emit_byte(static_cast<std::uint8_t>(index));
        return true;
    }

    void BytecodeCompiler::report_error(const Token &token, const std::string &message)
    {
        errors_.push_back({message, token.line, token.column});
    }

    void BytecodeCompiler::begin_scope()
    {
        ++scope_depth_;
    }

    void BytecodeCompiler::end_scope()
    {
        --scope_depth_;
        while (!locals_.empty() && locals_.back().depth > scope_depth_)
        {
            emit_opcode(OpCode::POP);
            locals_.pop_back();
        }
    }

    int BytecodeCompiler::resolve_local(const Token &name)
    {
        for (int i = static_cast<int>(locals_.size()) - 1; i >= 0; --i)
        {
            if (locals_[i].name == name.lexeme)
                return locals_[i].slot;
        }

        return -1;
    }

    std::size_t BytecodeCompiler::emit_jump(OpCode opcode)
    {
        emit_opcode(opcode);
        // Reserve two bytes for the jump distance.
        emit_byte(0xff);
        emit_byte(0xff);
        return chunk_->code_size() - 2;
    }

    void BytecodeCompiler::patch_jump(std::size_t offset)
    {
        std::size_t distance = chunk_->code_size() - offset - 2;

        if (distance > 65535)
        {
            report_error(Token{TokenType::UNKNOWN, "", 0, 0, 0}, "Jump distance exceeds 65535 bytes.");
            return;
        }
        chunk_->patch_short(offset, static_cast<std::uint16_t>(distance));
    }

    void BytecodeCompiler::emit_loop(std::size_t loop_start)
    {
        emit_opcode(OpCode::LOOP);
        std::size_t distance = chunk_->code_size() - loop_start + 2;

        if (distance > 65535)
        {
            report_error(Token{TokenType::UNKNOWN, "", 0, 0, 0}, "Loop distance exceeds 65535 bytes.");
            emit_byte(0);
            emit_byte(0);
            return;
        }

        chunk_->write_short(static_cast<std::uint16_t>(distance));
    }

    void BytecodeCompiler::compile_statement(const Stmt &statement)
    {
        if (const auto *variable = dynamic_cast<const VariableStmt *>(&statement))
        {
            compile_variable(*variable);
            return;
        }

        if (const auto *print = dynamic_cast<const PrintStmt *>(&statement))
        {
            compile_print(*print);
            return;
        }

        if (const auto *expression = dynamic_cast<const ExpressionStmt *>(&statement))
        {
            compile_expression_statement(*expression);
            return;
        }

        if (const auto *block = dynamic_cast<const BlockStmt *>(&statement))
        {
            compile_block(*block);
            return;
        }

        if (const auto *conditional = dynamic_cast<const IfStmt *>(&statement))
        {
            compile_if(*conditional);
            return;
        }

        if (const auto *loop = dynamic_cast<const WhileStmt *>(&statement))
        {
            compile_while(*loop);
            return;
        }

        if (const auto *loop = dynamic_cast<const ForStmt *>(&statement))
        {
            compile_for(*loop);
            return;
        }

        if (dynamic_cast<const BreakStmt *>(&statement))
        {
            compile_break();
            return;
        }

        if (dynamic_cast<const ContinueStmt *>(&statement))
        {
            compile_continue();
            return;
        }

        if (const auto *return_stmt = dynamic_cast<const ReturnStmt *>(&statement))
        {
            compile_return(*return_stmt);
            return;
        }

        report_error(Token{TokenType::UNKNOWN, "", 0, 0, 0}, "Unsupported statement type.");
    }

    void BytecodeCompiler::compile_block(const BlockStmt &statement)
    {
        begin_scope();

        for (const auto &child : statement.statements)
        {
            if (child)
                compile_statement(*child);
        }

        end_scope();
    }

    void BytecodeCompiler::compile_variable(const VariableStmt &statement)
    {
        const std::string &name = statement.name.lexeme;

        // Prevent duplicate declarations in the same scope.
        for (auto it = locals_.rbegin(); it != locals_.rend(); ++it)
        {
            if (it->depth < scope_depth_)
                break;

            if (it->name == name)
            {
                report_error(statement.name, "Variable already declared in this scope: " + name);
                return;
            }
        }

        if (locals_.size() >= 256)
        {
            report_error(statement.name, "Maximum of 256 active local variables exceeded.");
            return;
        }

        compile_expression(*statement.initializer);
        std::uint8_t slot = static_cast<std::uint8_t>(locals_.size());
        emit_opcode(OpCode::DEFINE_LOCAL);
        emit_byte(slot);
        locals_.push_back({name, slot, scope_depth_});
    }

    void BytecodeCompiler::compile_print(const PrintStmt &statement)
    {
        compile_expression(*statement.expression);
        emit_opcode(OpCode::PRINT);
    }

    void BytecodeCompiler::compile_expression_statement(const ExpressionStmt &statement)
    {
        compile_expression(*statement.expression);
        emit_opcode(OpCode::POP);
    }

    void BytecodeCompiler::compile_if(const IfStmt &statement)
    {

        // Compile condition.
        compile_expression(*statement.condition);

        // Jump to else branch if false.
        std::size_t else_jump = emit_jump(OpCode::JUMP_IF_FALSE);

        // Remove true condition.
        emit_opcode(OpCode::POP);

        // Then branch.
        compile_statement(*statement.then_branch);

        // Skip else branch.
        std::size_t end_jump = emit_jump(OpCode::JUMP);

        // Patch false jump.
        patch_jump(else_jump);

        // Remove false condition.
        emit_opcode(OpCode::POP);

        // Else branch.
        if (statement.else_branch)
        {
            compile_statement(*statement.else_branch);
        }

        patch_jump(end_jump);
    }

    void BytecodeCompiler::compile_while(const WhileStmt &statement)
    {
        // Beginning of the loop condition.
        std::size_t loop_start = chunk_->code_size();

        // Evaluate condition.
        compile_expression(*statement.condition);

        // Exit when condition is false.
        std::size_t exit_jump = emit_jump(OpCode::JUMP_IF_FALSE);

        // Remove the true condition.
        emit_opcode(OpCode::POP);

        // Create a context for this loop.
        loop_contexts_.push_back({loop_start, locals_.size(), {}, {}, false});

        // Every loop body gets an implicit scope.
        begin_scope();

        compile_statement(*statement.body);
        end_scope();

        // Normal iteration: jump back to condition.
        emit_loop(loop_start);

        // Patch the false-condition exit.
        patch_jump(exit_jump);

        // Remove the false condition.
        emit_opcode(OpCode::POP);

        // Break jumps must land AFTER the false-condition POP.
        for (std::size_t jump : loop_contexts_.back().break_jumps)
        {
            patch_jump(jump);
        }

        // This loop is now fully compiled.
        loop_contexts_.pop_back();
    }

    void BytecodeCompiler::compile_for(const ForStmt &statement)
    {
        // Create the scope for the entire for loop.
        begin_scope();

        // Initializer runs exactly once.
        if (statement.initializer)
        {
            compile_statement(*statement.initializer);
        }

        // Start of condition evaluation.
        std::size_t loop_start = chunk_->code_size();
        std::size_t exit_jump = 0;

        if (statement.condition)
        {
            compile_expression(*statement.condition);
            exit_jump = emit_jump(OpCode::JUMP_IF_FALSE);
            // Remove true condition.
            emit_opcode(OpCode::POP);
        }

        // Set up the current loop context.
        loop_contexts_.push_back({loop_start, locals_.size(), {}, {}, true});

        // Give the body its own scope.
        begin_scope();

        if (statement.body)
        {
            compile_statement(*statement.body);
        }

        end_scope();

        // Continue statements must land here.
        // std::size_t increment_start = chunk_->code_size();

        for (std::size_t jump : loop_contexts_.back().continue_jumps)
        {
            patch_jump(jump);
        }

        // Increment runs after each normal iteration and continue.
        if (statement.increment)
        {
            compile_expression(*statement.increment);
            emit_opcode(OpCode::POP);
        }

        // Go back to condition.
        emit_loop(loop_start);

        if (statement.condition)
        {
            // Condition-false exit.
            patch_jump(exit_jump);

            // Remove false condition.
            emit_opcode(OpCode::POP);
        }

        // Break statements land after the condition cleanup.
        for (std::size_t jump : loop_contexts_.back().break_jumps)
        {
            patch_jump(jump);
        }

        loop_contexts_.pop_back();

        // Remove the initializer variable when the loop finishes.
        end_scope();
    }

    void BytecodeCompiler::compile_expression(const Expr &expression)
    {
        // Literals
        if (const auto *literal = dynamic_cast<const LiteralExpr *>(&expression))
        {
            std::visit([this](const auto &value)
                {
                    using T = std::decay_t<decltype(value)>;

                    if constexpr (std::is_same_v<T, std::nullptr_t>)
                    {
                        emit_constant(Value(nullptr), Token{TokenType::NULL_VALUE, "null", 0, 0, 0});
                    }
                    else
                    {
                        emit_constant(Value(value), Token{TokenType::UNKNOWN, "", 0, 0, 0});
                    }
                },
                literal->value);

            return;
        }

        // Variables
        if (const auto *variable = dynamic_cast<const VariableExpr *>(&expression))
        {
            int slot = resolve_local(variable->name);

            if (slot == -1)
            {
                report_error(variable->name, "Undefined variable: " + variable->name.lexeme);
                return;
            }

            emit_opcode(OpCode::GET_LOCAL);
            emit_byte(static_cast<std::uint8_t>(slot));
            return;
        }

        // Grouping
        if (const auto *grouping = dynamic_cast<const GroupingExpr *>(&expression))
        {
            compile_expression(*grouping->expression);
            return;
        }

        // Unary
        if (const auto *unary = dynamic_cast<const UnaryExpr *>(&expression))
        {
            compile_expression(*unary->right);
            if (unary->operation.type == TokenType::MINUS)
            {
                emit_opcode(OpCode::NEGATE);
            }
            else
            {
                report_error(unary->operation, "Unsupported unary operator.");
            }
            return;
        }

        // Binary
        if (const auto *binary = dynamic_cast<const BinaryExpr *>(&expression))
        {
            compile_expression(*binary->left);
            compile_expression(*binary->right);

            OpCode opcode;

            switch (binary->operation.type)
            {
            case TokenType::PLUS:
                opcode = OpCode::ADD;
                break;

            case TokenType::MINUS:
                opcode = OpCode::SUBTRACT;
                break;

            case TokenType::MULTIPLY:
                opcode = OpCode::MULTIPLY;
                break;

            case TokenType::DIVIDE:
                opcode = OpCode::DIVIDE;
                break;

            case TokenType::MODULO:
                opcode = OpCode::MODULO;
                break;

            case TokenType::EQUAL:
                opcode = OpCode::EQUAL;
                break;

            case TokenType::NOT_EQUAL:
                opcode = OpCode::NOT_EQUAL;
                break;

            case TokenType::GREATER:
                opcode = OpCode::GREATER;
                break;

            case TokenType::GREATER_EQUAL:
                opcode = OpCode::GREATER_EQUAL;
                break;

            case TokenType::LESS:
                opcode = OpCode::LESS;
                break;

            case TokenType::LESS_EQUAL:
                opcode = OpCode::LESS_EQUAL;
                break;

            default:
                report_error(binary->operation, "Unsupported binary operator.");
                return;
            }

            emit_opcode(opcode);
            return;
        }

        // Assignment
        if (const auto *assignment = dynamic_cast<const AssignmentExpr *>(&expression))
        {
            int slot = resolve_local(assignment->name);
            if (slot == -1)
            {
                report_error(assignment->name, "Undefined variable: " + assignment->name.lexeme);
                return;
            }

            compile_expression(*assignment->value);
            emit_opcode(OpCode::SET_LOCAL);
            emit_byte(static_cast<std::uint8_t>(slot));
            return;
        }

        if (const auto *call = dynamic_cast<const CallExpr *>(&expression))
        {
            compile_call(*call);
            return;
        }
        report_error(Token{TokenType::UNKNOWN, "", 0, 0, 0}, "Unknown expression type.");
    }

    void BytecodeCompiler::emit_loop_cleanup(std::size_t target_local_count)
    {
        if (locals_.size() < target_local_count)
        {
            report_error(Token{TokenType::UNKNOWN, "", 0, 0, 0}, "Invalid loop local state.");
            return;
        }

        std::size_t cleanup_count = locals_.size() - target_local_count;

        for (std::size_t i = 0; i < cleanup_count; ++i)
        {
            emit_opcode(OpCode::POP);
        }
    }

    void BytecodeCompiler::compile_break()
    {
        if (loop_contexts_.empty())
        {
            report_error(Token{TokenType::UNKNOWN, "break", 0, 0, 0}, "'break' used outside a loop.");
            return;
        }

        LoopContext &loop = loop_contexts_.back();

        // Remove locals belonging to the current loop body.
        emit_loop_cleanup(loop.local_count);

        // Record a jump that will be patched to the loop exit.
        std::size_t jump = emit_jump(OpCode::JUMP);
        loop.break_jumps.push_back(jump);
    }

    void BytecodeCompiler::compile_continue()
    {
        if (loop_contexts_.empty())
        {
            report_error(Token{TokenType::UNKNOWN, "continue", 0, 0, 0}, "'continue' used outside a loop.");
            return;
        }

        LoopContext &loop = loop_contexts_.back();
        emit_loop_cleanup(loop.local_count);

        if (loop.defer_continue)
        {
            // For loops: jump to the increment, which is emitted later.
            std::size_t jump = emit_jump(OpCode::JUMP);
            loop.continue_jumps.push_back(jump);
        }
        else
        {
            // While loops: jump directly to the condition.
            emit_loop(loop.loop_start);
        }
    }

    void BytecodeCompiler::compile_function(const FunctionStmt &statement)
    {
        const std::string &name = statement.name.lexeme;
        auto function_it = functions_.find(name);
        if (function_it == functions_.end() ||
            function_it->second.address_known)
            return;

        // Save the main program's compiler state.
        auto saved_locals = std::move(locals_);
        auto saved_loops = std::move(loop_contexts_);
        int saved_scope = scope_depth_;

        // Each function gets independent local variables and loops.
        locals_.clear();
        loop_contexts_.clear();
        scope_depth_ = 0;
        function_it->second.address = chunk_->code_size();
        function_it->second.address_known = true;

        // Parameters occupy the first local slots.
        for (std::size_t i = 0; i < statement.parameters.size(); ++i)
        {
            const auto &parameter = statement.parameters[i];
            locals_.push_back({parameter.name.lexeme, static_cast<std::uint8_t>(i), 0});
        }

        if (statement.body)
            compile_statement(*statement.body);

        // Implicit null return if execution reaches the end.
        emit_constant(Value(nullptr), statement.name);
        emit_opcode(OpCode::RETURN);

        // Restore main program state.
        locals_ = std::move(saved_locals);
        loop_contexts_ = std::move(saved_loops);
        scope_depth_ = saved_scope;
    }

    void BytecodeCompiler::compile_return(const ReturnStmt &statement)
    {
        if (statement.value)
        {
            compile_expression(*statement.value);
        }
        else
        {
            emit_constant(Value(nullptr), statement.keyword);
        }

        emit_opcode(OpCode::RETURN);
    }

    void BytecodeCompiler::compile_call(const CallExpr &expression)
    {
        const auto *callee = dynamic_cast<const VariableExpr *>(expression.callee.get());

        if (!callee)
        {
            report_error(Token{TokenType::UNKNOWN, "", 0, 0, 0}, "Only direct function calls are supported.");
            return;
        }

        const std::string &name = callee->name.lexeme;
        auto it = functions_.find(name);

        if (it == functions_.end())
        {
            report_error(callee->name, "Undefined function: " + name);
            return;
        }

        if (expression.arguments.size() != it->second.parameter_count)
        {
            report_error(callee->name, "Incorrect number of arguments for function: " + name);
            return;
        }

        if (expression.arguments.size() > 255)
        {
            report_error(callee->name, "Maximum of 255 arguments exceeded.");
            return;
        }

        // Arguments are pushed in order.
        for (const auto &argument : expression.arguments)
            compile_expression(*argument);

        emit_opcode(OpCode::CALL);

        // Reserve two bytes for the absolute function address.
        std::size_t address_offset = chunk_->code_size();

        emit_byte(0xff);
        emit_byte(0xff);

        // Argument count.
        emit_byte(static_cast<std::uint8_t>(expression.arguments.size()));
        pending_calls_.push_back({address_offset, name, callee->name});
    }

    void BytecodeCompiler::patch_function_calls()
    {
        for (const auto &call : pending_calls_)
        {
            auto it = functions_.find(call.function_name);

            if (it == functions_.end() ||
                !it->second.address_known)
            {
                report_error(call.token, "Function address not resolved: " + call.function_name);
                continue;
            }

            if (it->second.address > 65535)
            {
                report_error(call.token, "Function address exceeds 65535 bytes.");
                continue;
            }

            chunk_->patch_short(call.address_offset, static_cast<std::uint16_t>(it->second.address));
        }
    }
}