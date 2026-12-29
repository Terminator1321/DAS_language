#pragma once

#include "das/statement.hpp"
#include "das/types.hpp"
#include <string>
#include <vector>
#include <unordered_map>
#include <optional>

namespace das
{
    struct SemanticError
    {
        std::string message;
        std::size_t line;
        std::size_t column;
    };

    class SemanticAnalyzer
    {
    private:
        struct Symbol
        {
            bool is_mutable;
            ValueType type;
        };

        struct FunctionInfo
        {
            std::vector<ValueType> parameter_types;
            ValueType return_type;
            Token declaration;
        };

        using FunctionTable = std::unordered_map<std::string, FunctionInfo>;

        FunctionTable functions_;
        std::optional<ValueType> current_function_return_type_;

        using Scope = std::unordered_map<std::string, Symbol>;

        std::vector<Scope> scopes_;
        std::vector<SemanticError> errors_;

    public:
        void analyze(const std::vector<std::unique_ptr<Stmt>> &statements);
        const std::vector<SemanticError> &errors() const;

    private:
        void analyze_statement(const Stmt &statement);
        ValueType analyze_expression(const Expr &expression);
        ValueType get_declared_type(TokenType type) const;
        void register_functions(const std::vector<std::unique_ptr<Stmt>> &statements);
        void analyze_function(const FunctionStmt &function);
        bool is_compatible(ValueType expected, ValueType actual) const;
        void begin_scope();
        void end_scope();
        void declare_variable(const Token &name, bool is_mutable, ValueType type);
        const Symbol *resolve_variable(const std::string &name) const;
        void report_error(const Token &token, const std::string &message);
    };

}