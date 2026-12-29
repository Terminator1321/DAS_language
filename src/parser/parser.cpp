#include "das/parser.hpp"

#include <utility>
#include <optional>

namespace
{
    int get_precedence(das::TokenType type)
    {
        using das::TokenType;

        switch (type)
        {
        case TokenType::ASSIGN:
            return 1;

        case TokenType::EQUAL:
        case TokenType::NOT_EQUAL:
            return 2;

        case TokenType::GREATER:
        case TokenType::GREATER_EQUAL:
        case TokenType::LESS:
        case TokenType::LESS_EQUAL:
            return 3;

        case TokenType::PLUS:
        case TokenType::MINUS:
            return 4;

        case TokenType::MULTIPLY:
        case TokenType::DIVIDE:
        case TokenType::MODULO:
            return 5;

        default:
            return 0;
        }
    }

}

namespace das
{
    Parser::Parser(const std::vector<Token> &tokens) : tokens_(tokens) {}

    const std::vector<ParseError> &Parser::errors() const
    {
        return errors_;
    }

    bool Parser::is_at_end() const
    {
        return peek().type == TokenType::END_OF_FILE;
    }

    const Token &Parser::peek() const
    {
        return tokens_[current_];
    }

    const Token &Parser::previous() const
    {
        return tokens_[current_ - 1];
    }

    const Token &Parser::advance()
    {
        if (!is_at_end())
        {
            ++current_;
        }
        return previous();
    }

    bool Parser::check(TokenType type) const
    {
        if (is_at_end())
        {
            return false;
        }
        return peek().type == type;
    }

    bool Parser::match(TokenType type)
    {
        if (!check(type))
        {
            return false;
        }
        advance();
        return true;
    }

    const Token &Parser::consume(TokenType type, const std::string &message)
    {
        if (check(type))
        {
            return advance();
        }

        report_error(message);
        throw ParsePanic{};
    }

    void Parser::report_error(const std::string &message)
    {
        errors_.push_back({message, peek().line, peek().column});
    }

    void Parser::synchronize()
    {
        if (!is_at_end())
        {
            advance();
        }

        while (!is_at_end())
        {
            if (previous().type == TokenType::SEMICOLON)
            {
                return;
            }

            switch (peek().type)
            {
            case TokenType::EX:
            case TokenType::LOYAL:
            case TokenType::YAP:
            case TokenType::IF:
            case TokenType::WHILE:
            case TokenType::LEFT_BRACE:
            case TokenType::BREAK:
            case TokenType::CONTINUE:
            case TokenType::MOMMY:
            case TokenType::KARMA:
                return;

            default:
                break;
            }

            advance();
        }
    }

    std::vector<std::unique_ptr<Stmt>> Parser::parse()
    {
        std::vector<std::unique_ptr<Stmt>> statements;
        while (!is_at_end())
        {
            try
            {
                statements.push_back(declaration());
            }
            catch (const ParsePanic &)
            {
                synchronize();
            }
        }
        return statements;
    }

    std::unique_ptr<Stmt> Parser::declaration()
    {
        if (match(TokenType::MOMMY))
        {
            return function_declaration();
        }

        if (match(TokenType::EX) || match(TokenType::LOYAL))
        {
            return variable_declaration();
        }

        return statement();
    }

    std::unique_ptr<Stmt> Parser::variable_declaration()
    {
        bool is_mutable = previous().type == TokenType::EX;
        Token name = consume(TokenType::IDENTIFIER, "Expected variable name after declaration keyword.");
        std::optional<Token> type_annotation;

        if (match(TokenType::COLON))
        {
            switch (peek().type)
            {
            case TokenType::TYPE_INT:
            case TokenType::TYPE_FLOAT:
            case TokenType::TYPE_BOOL:
            case TokenType::TYPE_STRING:
            case TokenType::TYPE_DYNAMIC:
            case TokenType::TYPE_VOID:
                type_annotation = advance();
                break;

            default:
                report_error("Expected a valid type after ':'.");
                throw ParsePanic{};
            }
        }

        consume(TokenType::ASSIGN, "Expected '=' after variable declaration.");
        auto initializer = expression();
        consume(TokenType::SEMICOLON, "Expected ';' after variable declaration.");
        return std::make_unique<VariableStmt>(std::move(name), is_mutable, std::move(type_annotation), std::move(initializer));
    }

    std::unique_ptr<Stmt> Parser::function_declaration()
    {
        Token name = consume(TokenType::IDENTIFIER, "Expected function name after 'mommy'.");
        consume(TokenType::LEFT_PAREN, "Expected '(' after function name.");
        std::vector<FunctionParameter> parameters;

        if (!check(TokenType::RIGHT_PAREN))
        {
            do
            {
                Token parameter_name = consume(TokenType::IDENTIFIER, "Expected parameter name.");
                consume(TokenType::COLON, "Expected ':' after parameter name.");
                Token parameter_type = advance();

                switch (parameter_type.type)
                {
                case TokenType::TYPE_INT:
                case TokenType::TYPE_FLOAT:
                case TokenType::TYPE_BOOL:
                case TokenType::TYPE_STRING:
                case TokenType::TYPE_DYNAMIC:
                    break;

                default:
                    report_error("Invalid parameter type.");
                    throw ParsePanic{};
                }

                parameters.emplace_back(std::move(parameter_name), std::move(parameter_type));
            } while (match(TokenType::COMMA));
        }

        consume(TokenType::RIGHT_PAREN, "Expected ')' after parameters.");
        consume(TokenType::COLON, "Expected ':' before return type.");
        Token return_type = advance();

        switch (return_type.type)
        {
        case TokenType::TYPE_INT:
        case TokenType::TYPE_FLOAT:
        case TokenType::TYPE_BOOL:
        case TokenType::TYPE_STRING:
        case TokenType::TYPE_DYNAMIC:
        case TokenType::TYPE_VOID:
            break;

        default:
            report_error("Invalid function return type.");
            throw ParsePanic{};
        }

        consume(TokenType::LEFT_BRACE, "Expected '{' before function body.");
        ++function_depth_;
        std::unique_ptr<Stmt> body;

        try
        {
            body = block_statement();
        }
        catch (...)
        {
            --function_depth_;
            throw;
        }

        --function_depth_;
        return std::make_unique<FunctionStmt>(std::move(name), std::move(parameters), std::move(return_type), std::move(body));
    }

    std::unique_ptr<Stmt> Parser::statement()
    {
        if (match(TokenType::YAP))
        {
            return print_statement();
        }

        if (match(TokenType::IF))
        {
            return if_statement();
        }

        if (match(TokenType::WHILE))
        {
            return while_statement();
        }

        if (match(TokenType::BREAK))
        {
            return break_statement();
        }

        if (match(TokenType::CONTINUE))
        {
            return continue_statement();
        }

        if (match(TokenType::LEFT_BRACE))
        {
            return block_statement();
        }

        if (match(TokenType::FOR))
        {
            return for_statement();
        }

        if (match(TokenType::KARMA))
        {
            return return_statement();
        }
        return expression_statement();
    }

    std::unique_ptr<Stmt> Parser::print_statement()
    {
        auto value = expression();
        consume(TokenType::SEMICOLON, "Expected ';' after output expression.");
        return std::make_unique<PrintStmt>(std::move(value));
    }

    std::unique_ptr<Stmt> Parser::if_statement()
    {
        consume(TokenType::LEFT_PAREN, "Expected '(' after 'if'.");
        auto condition = expression();
        consume(TokenType::RIGHT_PAREN, "Expected ')' after if condition.");
        auto then_branch = statement();
        std::unique_ptr<Stmt> else_branch = nullptr;

        if (match(TokenType::ELSE))
        {
            else_branch = statement();
        }

        return std::make_unique<IfStmt>(std::move(condition), std::move(then_branch), std::move(else_branch));
    }

    std::unique_ptr<Stmt> Parser::while_statement()
    {
        consume(TokenType::LEFT_PAREN, "Expected '(' after 'while'.");
        auto condition = expression();
        consume(TokenType::RIGHT_PAREN, "Expected ')' after while condition.");
        // We are now parsing inside a loop.
        ++loop_depth_;
        std::unique_ptr<Stmt> body;

        try
        {
            body = statement();
        }
        catch (...)
        {
            --loop_depth_;
            throw;
        }

        --loop_depth_;
        return std::make_unique<WhileStmt>(std::move(condition), std::move(body));
    }

    std::unique_ptr<Stmt> Parser::for_statement()
    {
        consume(TokenType::LEFT_PAREN, "Expected '(' after 'for'.");

        // Initializer
        std::unique_ptr<Stmt> initializer = nullptr;

        if (match(TokenType::SEMICOLON))
        {
            // Empty initializer.
        }
        else if (match(TokenType::EX) || match(TokenType::LOYAL))
        {
            initializer = variable_declaration();
        }
        else
        {
            initializer = expression_statement();
        }

        // Condition
        std::unique_ptr<Expr> condition = nullptr;

        if (!check(TokenType::SEMICOLON))
        {
            condition = expression();
        }

        consume(TokenType::SEMICOLON, "Expected ';' after for condition.");

        // Increment
        std::unique_ptr<Expr> increment = nullptr;

        if (!check(TokenType::RIGHT_PAREN))
        {
            increment = expression();
        }

        consume(TokenType::RIGHT_PAREN, "Expected ')' after for clauses.");

        // The body is inside a loop.
        ++loop_depth_;
        std::unique_ptr<Stmt> body;

        try
        {
            body = statement();
        }
        catch (...)
        {
            --loop_depth_;
            throw;
        }

        --loop_depth_;
        return std::make_unique<ForStmt>(std::move(initializer), std::move(condition), std::move(increment), std::move(body));
    }

    std::unique_ptr<Stmt> Parser::break_statement()
    {
        if (loop_depth_ == 0)
        {
            report_error("'break' can only be used inside a loop.");
            throw ParsePanic{};
        }
        consume(TokenType::SEMICOLON, "Expected ';' after 'break'.");
        return std::make_unique<BreakStmt>();
    }

    std::unique_ptr<Stmt> Parser::continue_statement()
    {
        if (loop_depth_ == 0)
        {
            report_error("'continue' can only be used inside a loop.");
            throw ParsePanic{};
        }
        consume(TokenType::SEMICOLON, "Expected ';' after 'continue'.");
        return std::make_unique<ContinueStmt>();
    }

    std::unique_ptr<Stmt> Parser::return_statement()
    {
        Token keyword = previous();
        if (function_depth_ == 0)
        {
            report_error("'karma' can only be used inside a function.");
            throw ParsePanic{};
        }

        std::unique_ptr<Expr> value = nullptr;

        if (!check(TokenType::SEMICOLON))
        {
            value = expression();
        }

        consume(TokenType::SEMICOLON, "Expected ';' after return statement.");
        return std::make_unique<ReturnStmt>(std::move(keyword), std::move(value));
    }

    std::unique_ptr<Stmt> Parser::block_statement()
    {
        std::vector<std::unique_ptr<Stmt>> statements;
        while (!check(TokenType::RIGHT_BRACE) && !is_at_end())
        {
            statements.push_back(declaration());
        }

        consume(TokenType::RIGHT_BRACE, "Expected '}' after block.");
        return std::make_unique<BlockStmt>(std::move(statements));
    }

    std::unique_ptr<Stmt> Parser::expression_statement()
    {
        auto expr = expression();
        consume(TokenType::SEMICOLON, "Expected ';' after expression.");
        return std::make_unique<ExpressionStmt>(std::move(expr));
    }

    std::unique_ptr<Expr> Parser::expression()
    {
        return parse_precedence(1);
    }

    std::unique_ptr<Expr> Parser::finish_call(std::unique_ptr<Expr> callee)
    {
        std::vector<std::unique_ptr<Expr>> arguments;
        if (!check(TokenType::RIGHT_PAREN))
        {
            do
            {
                arguments.push_back(expression());
                if (arguments.size() > 255)
                {
                    report_error("Cannot have more than 255 arguments.");
                    throw ParsePanic{};
                }

            } while (match(TokenType::COMMA));
        }

        consume(TokenType::RIGHT_PAREN, "Expected ')' after arguments.");
        return std::make_unique<CallExpr>(std::move(callee), std::move(arguments));
    }

    std::unique_ptr<Expr> Parser::parse_precedence(int precedence)
    {
        std::unique_ptr<Expr> left;
        // PREFIX EXPRESSIONS
        if (match(TokenType::MINUS))
        {
            Token operation = previous();
            auto right = parse_precedence(6);
            left = std::make_unique<UnaryExpr>(std::move(operation), std::move(right));
        }
        // PRIMARY EXPRESSIONS
        else if (match(TokenType::INTEGER))
        {
            long long value = std::stoll(previous().lexeme);
            left = std::make_unique<LiteralExpr>(value);
        }
        else if (match(TokenType::FLOAT))
        {
            double value = std::stod(previous().lexeme);
            left = std::make_unique<LiteralExpr>(value);
        }
        else if (match(TokenType::STRING))
        {
            std::string value = previous().lexeme;

            // Remove surrounding quotation marks.
            if (value.size() >= 2)
            {
                value = value.substr(1, value.size() - 2);
            }
            left = std::make_unique<LiteralExpr>(std::move(value));
        }
        else if (match(TokenType::TRUE))
        {
            left = std::make_unique<LiteralExpr>(true);
        }
        else if (match(TokenType::FALSE))
        {

            left = std::make_unique<LiteralExpr>(false);
        }
        else if (match(TokenType::NULL_VALUE))
        {

            left = std::make_unique<LiteralExpr>(nullptr);
        }
        else if (match(TokenType::IDENTIFIER))
        {

            left = std::make_unique<VariableExpr>(previous());
        }
        else if (match(TokenType::LEFT_PAREN))
        {
            auto expression = parse_precedence(1);
            consume(TokenType::RIGHT_PAREN, "Expected ')' after expression.");
            left = std::make_unique<GroupingExpr>(std::move(expression));
        }
        else
        {

            report_error("Expected an expression.");
            throw ParsePanic{};
        }

        // INFIX AND POSTFIX EXPRESSIONS
        while (true)
        {
            // Function calls have higher precedence than arithmetic.
            if (check(TokenType::LEFT_PAREN))
            {
                advance();
                left = finish_call(std::move(left));
                continue;
            }

            int current_precedence = get_precedence(peek().type);

            if (current_precedence < precedence)
            {
                break;
            }

            Token operation = advance();

            // ASSIGNMENT: RIGHT ASSOCIATIVE
            if (operation.type == TokenType::ASSIGN)
            {
                auto *variable = dynamic_cast<VariableExpr *>(left.get());

                if (variable == nullptr)
                {
                    report_error("Invalid assignment target.");
                    throw ParsePanic{};
                }

                Token name = variable->name;
                auto value = parse_precedence(current_precedence);
                left = std::make_unique<AssignmentExpr>(std::move(name), std::move(value));
            }
            // BINARY OPERATORS: LEFT ASSOCIATIVE
            else
            {
                auto right = parse_precedence(current_precedence + 1);
                left = std::make_unique<BinaryExpr>(std::move(left), std::move(operation), std::move(right));
            }
        }
        return left;
    }
}