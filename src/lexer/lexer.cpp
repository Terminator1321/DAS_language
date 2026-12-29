#include "das/lexer.hpp"
#include <utility>

namespace das
{
    Lexer::Lexer(std::string source) : source_(std::move(source)) {}

    bool Lexer::is_at_end() const
    {
        return current_ >= source_.size();
    }

    char Lexer::advance()
    {
        if (is_at_end())
        {
            return '\0';
        }

        char character = source_[current_++];

        if (character == '\n')
        {
            line_++;
            column_ = 1;
        }
        else
        {
            column_++;
        }

        return character;
    }

    char Lexer::peek() const
    {
        if (is_at_end())
        {
            return '\0';
        }
        return source_[current_];
    }

    char Lexer::peek_next() const
    {
        if (current_ + 1 >= source_.size())
        {
            return '\0';
        }
        return source_[current_ + 1];
    }

    bool Lexer::match(char expected)
    {
        if (is_at_end())
        {
            return false;
        }
        if (source_[current_] != expected)
        {
            return false;
        }
        advance();
        return true;
    }

    void Lexer::add_token(TokenType type)
    {
        std::string lexeme = source_.substr(start_, current_ - start_);
        tokens_.push_back({type, lexeme, start_line_, start_column_, start_});
    }

    void Lexer::skip_whitespace()
    {
        while (!is_at_end())
        {
            char character = peek();
            switch (character)
            {
            case ' ':
            case '\r':
            case '\t':
            case '\n':
                advance();
                break;
            default:
                return;
            }
        }
    }

    void Lexer::report_error(const std::string &message)
    {
        errors_.push_back({message, start_line_, start_column_});
    }

    void Lexer::scan_tokens()
    {
        tokens_.clear();
        errors_.clear();
        start_ = 0;
        current_ = 0;
        line_ = 1;
        column_ = 1;

        while (!is_at_end())
        {
            skip_whitespace();
            if (is_at_end())
            {
                break;
            }
            start_ = current_;
            start_line_ = line_;
            start_column_ = column_;
            scan_token();
        }
        tokens_.push_back({TokenType::END_OF_FILE, "", line_, column_, current_});
    }

    const std::vector<Token> &Lexer::tokens() const
    {
        return tokens_;
    }

    const std::vector<LexError> &Lexer::errors() const
    {
        return errors_;
    }

    void Lexer::scan_string()
    {
        while (peek() != '"' && !is_at_end())
        {
            // Strings cannot contain raw newlines for now.
            if (peek() == '\n')
            {
                report_error("Unterminated string literal");
                return;
            }

            if (peek() == '\\')
            {
                advance(); // Consume backslash.
                if (is_at_end())
                {
                    report_error("Unterminated string escape");
                    return;
                }
                char escaped = advance();

                switch (escaped)
                {
                case 'n':
                case 't':
                case '"':
                case '\\':
                    break;

                default:
                    report_error("Invalid escape sequence");
                    break;
                }
            }
            else
            {
                advance();
            }
        }

        if (is_at_end())
        {
            report_error("Unterminated string literal");
            return;
        }

        advance(); // Consume closing quotation mark.
        add_token(TokenType::STRING);
    }

    void Lexer::scan_token()
    {
        char character = advance();
        switch (character)
        {
        // Parentheses
        case '(':
            add_token(TokenType::LEFT_PAREN);
            break;
        case ')':
            add_token(TokenType::RIGHT_PAREN);
            break;

        // Braces
        case '{':
            add_token(TokenType::LEFT_BRACE);
            break;
        case '}':
            add_token(TokenType::RIGHT_BRACE);
            break;

        // Brackets
        case '[':
            add_token(TokenType::LEFT_BRACKET);
            break;
        case ']':
            add_token(TokenType::RIGHT_BRACKET);
            break;

        // Punctuation
        case ',':
            add_token(TokenType::COMMA);
            break;
        case '.':
            add_token(TokenType::DOT);
            break;
        case ';':
            add_token(TokenType::SEMICOLON);
            break;
        case ':':
            add_token(TokenType::COLON);
            break;

        // Arithmetic operators
        case '+':
            add_token(TokenType::PLUS);
            break;
        case '-':
            add_token(TokenType::MINUS);
            break;
        case '*':
            add_token(TokenType::MULTIPLY);
            break;
        case '/':
            if (match('\\'))
            {
                skip_single_line_comment();
            }
            else
            {
                add_token(TokenType::DIVIDE);
            }
            break;

        case '\\':
            if (match('/'))
            {
                skip_multiline_comment();
            }
            else
            {
                report_error("Unexpected character '\\'");
            }
            break;
        case '%':
            add_token(TokenType::MODULO);
            break;

        // Assignment and comparison
        case '=':
            add_token(match('=') ? TokenType::EQUAL : TokenType::ASSIGN);
            break;

        case '!':
            if (match('='))
            {
                add_token(TokenType::NOT_EQUAL);
            }
            else
            {
                report_error("Unexpected character '!'");
            }
            break;

        case '>':
            add_token(match('=') ? TokenType::GREATER_EQUAL : TokenType::GREATER);
            break;

        case '<':
            add_token(match('=') ? TokenType::LESS_EQUAL : TokenType::LESS);
            break;

        case '"':
            scan_string();
            break;

        default:
            if (is_digit(character))
            {
                scan_number();
            }
            else if (is_alpha(character))
            {
                scan_identifier();
            }
            else
            {
                report_error("Unexpected character");
            }
            break;
        }
    }

    bool Lexer::is_alpha(char character) const
    {
        return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') || character == '_';
    }

    bool Lexer::is_digit(char character) const
    {
        return character >= '0' && character <= '9';
    }

    bool Lexer::is_alphanumeric(char character) const
    {
        return is_alpha(character) || is_digit(character);
    }

    TokenType Lexer::check_keyword(const std::string &text)
    {
        static const std::unordered_map<std::string, TokenType> keywords = {
            {"mommy", TokenType::MOMMY},
            {"ex", TokenType::EX},
            {"loyal", TokenType::LOYAL},
            {"if", TokenType::IF},
            {"else", TokenType::ELSE},
            {"while", TokenType::WHILE},
            {"for", TokenType::FOR},
            {"in", TokenType::IN},
            {"break", TokenType::BREAK},
            {"continue", TokenType::CONTINUE},
            {"karma", TokenType::KARMA},
            {"true", TokenType::TRUE},
            {"false", TokenType::FALSE},
            {"null", TokenType::NULL_VALUE},
            {"involve", TokenType::INVOLVE},
            {"yap", TokenType::YAP},
            {"int", TokenType::TYPE_INT},
            {"float", TokenType::TYPE_FLOAT},
            {"bool", TokenType::TYPE_BOOL},
            {"string", TokenType::TYPE_STRING},
            {"dynamic", TokenType::TYPE_DYNAMIC},
            {"void", TokenType::TYPE_VOID}};

        auto iterator = keywords.find(text);

        if (iterator != keywords.end())
        {
            return iterator->second;
        }
        return TokenType::IDENTIFIER;
    }

    void Lexer::skip_single_line_comment()
    {
        while (!is_at_end())
        {
            if (peek() == '/' && peek_next() == '\\')
            {
                advance();
                advance();
                return;
            }
            if (peek() == '\n')
            {
                report_error("Unterminated single-line comment");
                return;
            }
            advance();
        }
        report_error("Unterminated single-line comment");
    }

    void Lexer::skip_multiline_comment()
    {
        while (!is_at_end())
        {
            if (peek() == '\\' && peek_next() == '/')
            {
                advance();
                advance();
                return;
            }
            advance();
        }
        report_error("Unterminated multiline comment");
    }

    void Lexer::scan_identifier()
    {
        while (is_alphanumeric(peek()))
        {
            advance();
        }
        std::string text = source_.substr(start_, current_ - start_);
        TokenType type = check_keyword(text);
        add_token(type);
    }

    void Lexer::scan_number()
    {
        // Consume the remaining integer digits.
        while (is_digit(peek()))
        {
            advance();
        }

        // Check whether this number has a fractional part.
        // The next character must be a digit after the dot.
        if (peek() == '.' && is_digit(peek_next()))
        {
            advance(); // Consume '.'
            while (is_digit(peek()))
            {
                advance();
            }
            add_token(TokenType::FLOAT);
        }
        else
        {
            add_token(TokenType::INTEGER);
        }
    }
}