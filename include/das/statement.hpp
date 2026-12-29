#pragma once

#include <memory>
#include "das/token.hpp"
#include "das/expression.hpp"
#include <utility>
#include <vector>
#include <optional>

namespace das
{

    class Stmt
    {
    public:
        virtual ~Stmt() = default;
    };

    class VariableStmt : public Stmt
    {
    public:
        Token name;
        bool is_mutable;
        std::optional<Token> type_annotation;
        std::unique_ptr<Expr> initializer;
        VariableStmt(Token name, bool is_mutable, std::optional<Token> type_annotation, std::unique_ptr<Expr> initializer) : name(std::move(name)), is_mutable(is_mutable), type_annotation(std::move(type_annotation)), initializer(std::move(initializer)) {}
    };

    class PrintStmt : public Stmt
    {
    public:
        std::unique_ptr<Expr> expression;
        explicit PrintStmt(std::unique_ptr<Expr> expression) : expression(std::move(expression)) {}
    };

    class ExpressionStmt : public Stmt
    {
    public:
        std::unique_ptr<Expr> expression;
        explicit ExpressionStmt(std::unique_ptr<Expr> expression) : expression(std::move(expression)) {}
    };

    class BlockStmt : public Stmt
    {
    public:
        std::vector<std::unique_ptr<Stmt>> statements;
        explicit BlockStmt(std::vector<std::unique_ptr<Stmt>> statements) : statements(std::move(statements)) {}
    };

    class IfStmt : public Stmt
    {
    public:
        std::unique_ptr<Expr> condition;
        std::unique_ptr<Stmt> then_branch;
        std::unique_ptr<Stmt> else_branch;
        IfStmt(std::unique_ptr<Expr> condition, std::unique_ptr<Stmt> then_branch, std::unique_ptr<Stmt> else_branch) : condition(std::move(condition)), then_branch(std::move(then_branch)), else_branch(std::move(else_branch)) {}
    };

    class WhileStmt : public Stmt
    {
    public:
        std::unique_ptr<Expr> condition;
        std::unique_ptr<Stmt> body;
        WhileStmt(std::unique_ptr<Expr> condition, std::unique_ptr<Stmt> body) : condition(std::move(condition)), body(std::move(body)) {}
    };
    class BreakStmt : public Stmt
    {
    public:
        BreakStmt() = default;
    };

    class ContinueStmt : public Stmt
    {
    public:
        ContinueStmt() = default;
    };

    class ForStmt : public Stmt
    {
    public:
        std::unique_ptr<Stmt> initializer;
        std::unique_ptr<Expr> condition;
        std::unique_ptr<Expr> increment;
        std::unique_ptr<Stmt> body;

        ForStmt(std::unique_ptr<Stmt> initializer, std::unique_ptr<Expr> condition, std::unique_ptr<Expr> increment, std::unique_ptr<Stmt> body) : initializer(std::move(initializer)), condition(std::move(condition)), increment(std::move(increment)), body(std::move(body)) {}
    };

    struct FunctionParameter
    {
        Token name;
        Token type;
        FunctionParameter(Token name, Token type) : name(std::move(name)),type(std::move(type)){}
    };

    class FunctionStmt : public Stmt
    {
    public:
        Token name;
        std::vector<FunctionParameter> parameters;
        Token return_type;
        std::unique_ptr<Stmt> body;

        FunctionStmt(Token name,std::vector<FunctionParameter> parameters,Token return_type,std::unique_ptr<Stmt> body) : name(std::move(name)),parameters(std::move(parameters)),return_type(std::move(return_type)),body(std::move(body)){}
    };

    class ReturnStmt : public Stmt
    {
    public:
        Token keyword;
        std::unique_ptr<Expr> value;

        ReturnStmt(Token keyword, std::unique_ptr<Expr> value) : keyword(std::move(keyword)),value(std::move(value)){}
    };
}