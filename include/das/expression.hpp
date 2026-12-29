#pragma once

#include <memory>
#include <variant>
#include <string>
#include <utility>
#include "das/token.hpp"
#include <vector>

namespace das
{
    class Expr
    {
    public:
        virtual ~Expr() = default;
    };
    using LiteralValue = std::variant<std::nullptr_t, bool, long long, double, std::string>;

    class LiteralExpr : public Expr
    {
    public:
        LiteralValue value;
        explicit LiteralExpr(LiteralValue value) : value(std::move(value)) {}
    };

    class BinaryExpr : public Expr
    {
    public:
        std::unique_ptr<Expr> left;
        Token operation;
        std::unique_ptr<Expr> right;
        BinaryExpr(std::unique_ptr<Expr> left, Token operation, std::unique_ptr<Expr> right) : left(std::move(left)), operation(std::move(operation)), right(std::move(right)) {}
    };

    class UnaryExpr : public Expr
    {
    public:
        Token operation;
        std::unique_ptr<Expr> right;
        UnaryExpr(Token operation, std::unique_ptr<Expr> right) : operation(std::move(operation)), right(std::move(right)) {}
    };

    class VariableExpr : public Expr
    {
    public:
        Token name;
        explicit VariableExpr(Token name) : name(std::move(name)) {}
    };

    class GroupingExpr : public Expr
    {
    public:
        std::unique_ptr<Expr> expression;
        explicit GroupingExpr(std::unique_ptr<Expr> expression) : expression(std::move(expression)) {}
    };

    class AssignmentExpr : public Expr
    {
    public:
        Token name;
        std::unique_ptr<Expr> value;
        AssignmentExpr(Token name, std::unique_ptr<Expr> value) : name(std::move(name)), value(std::move(value)) {}
    };

    class CallExpr : public Expr
    {
    public:
        std::unique_ptr<Expr> callee;
        std::vector<std::unique_ptr<Expr>> arguments;

        CallExpr(std::unique_ptr<Expr> callee,std::vector<std::unique_ptr<Expr>> arguments) : callee(std::move(callee)),arguments(std::move(arguments)){}
    };
}