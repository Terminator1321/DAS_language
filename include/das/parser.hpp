#pragma once

#include "das/token.hpp"
#include "das/statement.hpp"

#include <vector>
#include <memory>
#include <string>

namespace das
{
    struct ParseError
    {
        std::string message;
        std::size_t line;
        std::size_t column;
    };

    class Parser
    {
    private:
        const std::vector<Token> &tokens_;
        std::size_t current_ = 0;
        std::vector<ParseError> errors_;
        int loop_depth_ = 0;
        int function_depth_ = 0;

    public:
        explicit Parser(const std::vector<Token> &tokens);
        std::vector<std::unique_ptr<Stmt>> parse();
        const std::vector<ParseError> &errors() const;

    private:
        // Declarations
        std::unique_ptr<Stmt> declaration();
        std::unique_ptr<Stmt> variable_declaration();

        // Statements
        std::unique_ptr<Stmt> statement();
        std::unique_ptr<Stmt> print_statement();
        std::unique_ptr<Stmt> if_statement();
        std::unique_ptr<Stmt> while_statement();
        std::unique_ptr<Stmt> block_statement();
        std::unique_ptr<Stmt> expression_statement();

        // Expressions
        std::unique_ptr<Expr> expression();
        std::unique_ptr<Expr> assignment();
        std::unique_ptr<Expr> parse_precedence(int precedence);

        // break and continue
        std::unique_ptr<Stmt> break_statement();
        std::unique_ptr<Stmt> continue_statement();

        // for loop
        std::unique_ptr<Stmt> for_statement();

        // Declarations
        std::unique_ptr<Stmt> function_declaration();

        // Statements
        std::unique_ptr<Stmt> return_statement();

        // Expressions
        std::unique_ptr<Expr> finish_call(std::unique_ptr<Expr> callee);

        // Token navigation
        bool is_at_end() const;
        const Token &peek() const;
        const Token &previous() const;
        const Token &advance();

        bool check(TokenType type) const;
        bool match(TokenType type);

        const Token &consume(TokenType type, const std::string &message);

        // Error handling
        void report_error(const std::string &message);
        void synchronize();

        struct ParsePanic
        {
        };
    };

}