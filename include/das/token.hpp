#pragma once

#include <string>
#include <cstddef>

namespace das {
    enum class TokenType {
        // Single-character tokens
        LEFT_PAREN,
        RIGHT_PAREN,
        LEFT_BRACE,
        RIGHT_BRACE,
        LEFT_BRACKET,
        RIGHT_BRACKET,

        COMMA,
        DOT,
        SEMICOLON,
        COLON,

        // Operators
        PLUS,
        MINUS,
        MULTIPLY,
        DIVIDE,
        MODULO,

        ASSIGN,
        EQUAL,
        NOT_EQUAL,

        GREATER,
        GREATER_EQUAL,
        LESS,
        LESS_EQUAL,

        // Literals
        IDENTIFIER,
        INTEGER,
        FLOAT,
        STRING,

        // DAS keywords
        MOMMY,
        EX,
        LOYAL,

        IF,
        ELSE,
        WHILE,
        FOR,
        IN,

        BREAK,
        CONTINUE,
        KARMA,

        TRUE,
        FALSE,
        NULL_VALUE,

        INVOLVE,
        YAP,

        // Types
        TYPE_INT,
        TYPE_FLOAT,
        TYPE_BOOL,
        TYPE_STRING,
        TYPE_DYNAMIC,
        TYPE_VOID,

        // Special
        END_OF_FILE,
        UNKNOWN
    };


    struct Token {
        TokenType type;
        std::string lexeme;
        std::size_t line;
        std::size_t column;
        std::size_t offset;
    };
    const char* token_type_name(TokenType type);
}
