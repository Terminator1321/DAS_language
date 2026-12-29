#include "das/semantic.hpp"

#include <variant>
#include <type_traits>
#include <string>
#include <utility>

namespace das
{
    void SemanticAnalyzer::begin_scope()
    {
        scopes_.emplace_back();
    }

    void SemanticAnalyzer::end_scope()
    {
        if (!scopes_.empty())
        {
            scopes_.pop_back();
        }
    }

    void SemanticAnalyzer::report_error(const Token &token, const std::string &message)
    {
        errors_.push_back({message, token.line, token.column});
    }

    const std::vector<SemanticError> &SemanticAnalyzer::errors() const
    {
        return errors_;
    }

    ValueType SemanticAnalyzer::get_declared_type(TokenType type) const
    {
        switch (type)
        {
        case TokenType::TYPE_INT:
            return ValueType::INT;
        case TokenType::TYPE_FLOAT:
            return ValueType::FLOAT;
        case TokenType::TYPE_BOOL:
            return ValueType::BOOL;
        case TokenType::TYPE_STRING:
            return ValueType::STRING;
        case TokenType::TYPE_DYNAMIC:
            return ValueType::DYNAMIC;
        case TokenType::TYPE_VOID:
            return ValueType::VOID;
        default:
            return ValueType::ERROR;
        }
    }

    void SemanticAnalyzer::register_functions(const std::vector<std::unique_ptr<Stmt>> &statements)
    {
        for (const auto &statement : statements)
        {
            auto *function = dynamic_cast<const FunctionStmt *>(statement.get());

            if (!function)
                continue;

            if (functions_.count(function->name.lexeme))
            {
                report_error(function->name, "Function '" + function->name.lexeme + "' is already declared.");
                continue;
            }

            FunctionInfo info;
            info.return_type = get_declared_type(function->return_type.type);
            info.declaration = function->name;

            if (info.return_type == ValueType::ERROR)
            {
                report_error(function->return_type, "Invalid function return type.");
            }

            for (const auto &parameter : function->parameters)
            {
                ValueType type = get_declared_type(parameter.type.type);

                if (type == ValueType::VOID || type == ValueType::ERROR)
                {
                    report_error(parameter.type, "Invalid parameter type.");
                }
                info.parameter_types.push_back(type);
            }
            functions_.emplace(function->name.lexeme, std::move(info));
        }
    }

    void SemanticAnalyzer::analyze_function(const FunctionStmt &function)
    {
        auto found = functions_.find(function.name.lexeme);

        if (found == functions_.end())
        {
            report_error(function.name, "Function was not registered.");
            return;
        }

        ValueType previous_return_type = current_function_return_type_.value_or(ValueType::ERROR);
        bool had_previous_function = current_function_return_type_.has_value();
        begin_scope();
        current_function_return_type_ = found->second.return_type;

        for (const auto &parameter : function.parameters)
        {
            ValueType type = get_declared_type(parameter.type.type);
            declare_variable(parameter.name, false, type);
        }

        analyze_statement(*function.body);
        end_scope();

        if (had_previous_function)
            current_function_return_type_ = previous_return_type;
        else
            current_function_return_type_.reset();
    }

    bool SemanticAnalyzer::is_compatible(ValueType expected, ValueType actual) const
    {
        return expected == actual || expected == ValueType::DYNAMIC || actual == ValueType::DYNAMIC || expected == ValueType::ERROR || actual == ValueType::ERROR;
    }

    void SemanticAnalyzer::declare_variable(const Token &name, bool is_mutable, ValueType type)
    {
        auto &scope = scopes_.back();
        if (scope.count(name.lexeme))
        {
            report_error(name, "Variable '" + name.lexeme + "' is already declared in this scope.");
            return;
        }

        scope[name.lexeme] = {is_mutable, type};
    }

    const SemanticAnalyzer::Symbol *SemanticAnalyzer::resolve_variable(const std::string &name) const
    {
        for (auto scope = scopes_.rbegin(); scope != scopes_.rend(); ++scope)
        {
            auto found = scope->find(name);
            if (found != scope->end())
            {
                return &found->second;
            }
        }
        return nullptr;
    }

    ValueType SemanticAnalyzer::analyze_expression(const Expr &expression)
    {

        if (auto *literal = dynamic_cast<const LiteralExpr *>(&expression))
        {
            return std::visit([](const auto &value) -> ValueType
                              {
                                  using T = std::decay_t<decltype(value)>;

                                  if constexpr (std::is_same_v<T, std::nullptr_t>)
                                  {
                                      return ValueType::NULL_TYPE;
                                  }
                                  else if constexpr (std::is_same_v<T, bool>)
                                  {
                                      return ValueType::BOOL;
                                  }
                                  else if constexpr (std::is_same_v<T, long long>)
                                  {
                                      return ValueType::INT;
                                  }
                                  else if constexpr (std::is_same_v<T, double>)
                                  {
                                      return ValueType::FLOAT;
                                  }
                                  else if constexpr (std::is_same_v<T, std::string>)
                                  {
                                      return ValueType::STRING;
                                  }

                                  return ValueType::ERROR; },
                              literal->value);
        }

        if (auto *variable = dynamic_cast<const VariableExpr *>(&expression))
        {
            const Symbol *symbol = resolve_variable(variable->name.lexeme);

            if (!symbol)
            {
                report_error(variable->name, "Undefined variable '" + variable->name.lexeme + "'.");
                return ValueType::ERROR;
            }
            return symbol->type;
        }

        if (auto *assignment = dynamic_cast<const AssignmentExpr *>(&expression))
        {
            const Symbol *symbol = resolve_variable(assignment->name.lexeme);
            ValueType value_type = analyze_expression(*assignment->value);
            if (!symbol)
            {
                report_error(assignment->name, "Assignment to undefined variable '" + assignment->name.lexeme + "'.");
                return ValueType::ERROR;
            }

            if (!symbol->is_mutable)
            {
                report_error(assignment->name, "Cannot assign to immutable variable '" + assignment->name.lexeme + "'.");
                return ValueType::ERROR;
            }

            if (!is_compatible(symbol->type, value_type))
            {
                report_error(assignment->name, "Cannot assign value of type '" + std::string(value_type_name(value_type)) + "' to variable of type '" + value_type_name(symbol->type) + "'.");
                return ValueType::ERROR;
            }
            return symbol->type;
        }

        if (auto *grouping = dynamic_cast<const GroupingExpr *>(&expression))
        {
            return analyze_expression(*grouping->expression);
        }

        if (auto *unary = dynamic_cast<const UnaryExpr *>(&expression))
        {
            ValueType right_type = analyze_expression(*unary->right);

            if (unary->operation.type == TokenType::MINUS)
            {
                if (right_type == ValueType::INT || right_type == ValueType::FLOAT || right_type == ValueType::DYNAMIC || right_type == ValueType::ERROR)
                {
                    return right_type;
                }
                report_error(unary->operation, "Unary '-' requires a numeric operand.");
                return ValueType::ERROR;
            }
            return ValueType::ERROR;
        }

        if (auto *binary = dynamic_cast<const BinaryExpr *>(&expression))
        {
            ValueType left_type = analyze_expression(*binary->left);
            ValueType right_type = analyze_expression(*binary->right);

            if (left_type == ValueType::ERROR || right_type == ValueType::ERROR)
            {
                return ValueType::ERROR;
            }

            TokenType op = binary->operation.type;

            if (op == TokenType::EQUAL || op == TokenType::NOT_EQUAL)
            {
                if (!is_compatible(left_type, right_type))
                {
                    report_error(binary->operation, "Equality operands must have compatible types.");
                    return ValueType::ERROR;
                }
                return ValueType::BOOL;
            }

            if (op == TokenType::GREATER || op == TokenType::GREATER_EQUAL || op == TokenType::LESS || op == TokenType::LESS_EQUAL)
            {

                bool numeric = (left_type == ValueType::INT || left_type == ValueType::FLOAT || left_type == ValueType::DYNAMIC) && (right_type == ValueType::INT || right_type == ValueType::FLOAT || right_type == ValueType::DYNAMIC);
                if (!numeric || !is_compatible(left_type, right_type))
                {
                    report_error(binary->operation, "Comparison requires compatible numeric operands.");
                    return ValueType::ERROR;
                }
                return ValueType::BOOL;
            }

            if (op == TokenType::PLUS && left_type == ValueType::STRING && right_type == ValueType::STRING)
            {
                return ValueType::STRING;
            }

            if (!is_compatible(left_type, right_type))
            {
                report_error(binary->operation, "Operator '" + binary->operation.lexeme + "' cannot combine '" + value_type_name(left_type) + "' and '" + value_type_name(right_type) + "'.");
                return ValueType::ERROR;
            }

            if (left_type == ValueType::DYNAMIC || right_type == ValueType::DYNAMIC)
            {
                return ValueType::DYNAMIC;
            }

            if (op == TokenType::MODULO)
            {
                if (left_type == ValueType::INT && right_type == ValueType::INT)
                {
                    return ValueType::INT;
                }
                report_error(binary->operation, "Operator '%' requires integer operands.");
                return ValueType::ERROR;
            }
            bool numeric = (left_type == ValueType::INT || left_type == ValueType::FLOAT) && (right_type == ValueType::INT || right_type == ValueType::FLOAT);

            if (!numeric)
            {
                report_error(binary->operation, "Arithmetic operators require numeric operands.");
                return ValueType::ERROR;
            }

            if (left_type != right_type)
            {
                report_error(binary->operation, "Mixed int and float arithmetic is not supported.");
                return ValueType::ERROR;
            }

            return left_type;

            // report_error(binary->operation, "Arithmetic operator requires numeric operands.");
            // return ValueType::ERROR;
        }
        if (auto *call = dynamic_cast<const CallExpr *>(&expression))
        {
            auto *callee = dynamic_cast<const VariableExpr *>(call->callee.get());
            if (!callee)
            {
                analyze_expression(*call->callee);
                for (const auto &argument : call->arguments)
                    analyze_expression(*argument);

                report_error(Token{TokenType::UNKNOWN, "", 0, 0, 0}, "Only named functions can be called currently.");
                return ValueType::ERROR;
            }

            std::vector<ValueType> argument_types;

            for (const auto &argument : call->arguments)
                argument_types.push_back(analyze_expression(*argument));

            auto found = functions_.find(callee->name.lexeme);

            if (found == functions_.end())
            {
                report_error(callee->name, "Undefined function '" + callee->name.lexeme + "'.");
                return ValueType::ERROR;
            }

            const FunctionInfo &function = found->second;

            if (argument_types.size() != function.parameter_types.size())
            {
                report_error(callee->name, "Function '" + callee->name.lexeme + "' expects " + std::to_string(function.parameter_types.size()) + " arguments, but received " + std::to_string(argument_types.size()) + ".");
                return ValueType::ERROR;
            }

            for (std::size_t i = 0; i < argument_types.size(); ++i)
            {
                if (!is_compatible(function.parameter_types[i], argument_types[i]))
                {
                    report_error(callee->name, "Argument " + std::to_string(i + 1) + " has incompatible type. Expected '" + value_type_name(function.parameter_types[i]) + "', received '" + value_type_name(argument_types[i]) + "'.");
                }
            }

            return function.return_type;
        }
        report_error(Token{TokenType::UNKNOWN, "", 0, 0, 0}, "Unsupported expression type.");
        return ValueType::ERROR;
    }

    void SemanticAnalyzer::analyze_statement(const Stmt &statement)
    {
        if (auto *variable = dynamic_cast<const VariableStmt *>(&statement))
        {
            ValueType initializer_type = analyze_expression(*variable->initializer);
            ValueType final_type = initializer_type;
            if (variable->type_annotation.has_value())
            {
                final_type = get_declared_type(variable->type_annotation->type);
                if (final_type == ValueType::VOID || final_type == ValueType::ERROR)
                {
                    report_error(*variable->type_annotation, "Invalid variable type.");
                }
                else if (!is_compatible(final_type, initializer_type))
                {
                    report_error(variable->name, "Cannot initialize '" + variable->name.lexeme + "' of type '" + value_type_name(final_type) + "' with type '" + value_type_name(initializer_type) + "'.");
                }
            }

            declare_variable(variable->name, variable->is_mutable, final_type);
            return;
        }

        if (auto *print = dynamic_cast<const PrintStmt *>(&statement))
        {
            analyze_expression(*print->expression);
            return;
        }

        if (auto *expression = dynamic_cast<const ExpressionStmt *>(&statement))
        {
            analyze_expression(*expression->expression);
            return;
        }

        if (auto *function = dynamic_cast<const FunctionStmt *>(&statement))
        {
            analyze_function(*function);
            return;
        }

        if (auto *return_stmt = dynamic_cast<const ReturnStmt *>(&statement))
        {
            if (!current_function_return_type_.has_value())
            {
                report_error(return_stmt->keyword, "'karma' can only be used inside a function.");

                if (return_stmt->value)
                    analyze_expression(*return_stmt->value);

                return;
            }

            ValueType expected = *current_function_return_type_;

            if (!return_stmt->value)
            {
                if (expected != ValueType::VOID)
                {
                    report_error(return_stmt->keyword, "Non-void function must return a value.");
                }

                return;
            }

            ValueType actual = analyze_expression(*return_stmt->value);

            if (expected == ValueType::VOID)
            {
                report_error(return_stmt->keyword, "Void functions cannot return a value.");
            }
            else if (!is_compatible(expected, actual))
            {
                report_error(return_stmt->keyword, "Return type mismatch. Expected '" + std::string(value_type_name(expected)) + "', received '" + value_type_name(actual) + "'.");
            }
            return;
        }

        if (auto *block = dynamic_cast<const BlockStmt *>(&statement))
        {
            begin_scope();
            for (const auto &child : block->statements)
            {
                analyze_statement(*child);
            }
            end_scope();
            return;
        }

        if (auto *conditional = dynamic_cast<const IfStmt *>(&statement))
        {
            ValueType condition = analyze_expression(*conditional->condition);
            if (condition != ValueType::BOOL && condition != ValueType::DYNAMIC && condition != ValueType::ERROR)
            {
                report_error(Token{TokenType::IF, "if", 0, 0, 0}, "If condition must be bool.");
            }
            analyze_statement(*conditional->then_branch);
            if (conditional->else_branch)
            {
                analyze_statement(*conditional->else_branch);
            }
            return;
        }

        if (auto *loop = dynamic_cast<const WhileStmt *>(&statement))
        {
            ValueType condition = analyze_expression(*loop->condition);
            if (condition != ValueType::BOOL && condition != ValueType::DYNAMIC && condition != ValueType::ERROR)
            {
                report_error(Token{TokenType::WHILE, "while", 0, 0, 0}, "While condition must be bool.");
            }
            analyze_statement(*loop->body);
            return;
        }

        if (auto *loop = dynamic_cast<const ForStmt *>(&statement))
        {
            // Create a scope for the entire for loop.
            begin_scope();

            // 1. Analyze initializer (declares i).
            if (loop->initializer)
            {
                analyze_statement(*loop->initializer);
            }

            // 2. Analyze condition.
            if (loop->condition)
            {
                ValueType condition = analyze_expression(*loop->condition);

                if (condition != ValueType::BOOL && condition != ValueType::DYNAMIC && condition != ValueType::ERROR)
                {
                    report_error(Token{TokenType::FOR, "for", 0, 0, 0}, "For condition must be bool.");
                }
            }

            // 3. Analyze body inside its own scope.
            begin_scope();

            if (loop->body)
            {
                analyze_statement(*loop->body);
            }

            end_scope();

            // 4. Analyze increment.
            if (loop->increment)
            {
                analyze_expression(*loop->increment);
            }

            // Destroy the for-loop scope.
            end_scope();

            return;
        }
        report_error(Token{TokenType::UNKNOWN, "", 0, 0, 0}, "Unsupported statement type.");
    }

    void SemanticAnalyzer::analyze(const std::vector<std::unique_ptr<Stmt>> &statements)
    {
        errors_.clear();
        scopes_.clear();
        functions_.clear();
        current_function_return_type_.reset();
        begin_scope();

        // Pass 1: Register all function signatures.
        register_functions(statements);

        // Pass 2: Analyze statements and function bodies.
        for (const auto &statement : statements)
        {
            analyze_statement(*statement);
        }

        end_scope();
    }
}