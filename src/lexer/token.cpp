#include "das/token.hpp"

namespace das {
    const char* token_type_name(TokenType type) {
        switch (type) {
            case TokenType::LEFT_PAREN: return "LEFT_PAREN";
            case TokenType::RIGHT_PAREN: return "RIGHT_PAREN";
            case TokenType::LEFT_BRACE: return "LEFT_BRACE";
            case TokenType::RIGHT_BRACE: return "RIGHT_BRACE";
            case TokenType::LEFT_BRACKET: return "LEFT_BRACKET";
            case TokenType::RIGHT_BRACKET: return "RIGHT_BRACKET";
            case TokenType::COMMA: return "COMMA";
            case TokenType::DOT: return "DOT";
            case TokenType::SEMICOLON:return "SEMICOLON";
            case TokenType::COLON:return "COLON";
            case TokenType::PLUS:return "PLUS";
            case TokenType::MINUS:return "MINUS";
            case TokenType::MULTIPLY:return "MULTIPLY";
            case TokenType::DIVIDE:return "DIVIDE";
            case TokenType::MODULO:return "MODULO";
            case TokenType::ASSIGN:return "ASSIGN";
            case TokenType::EQUAL:return "EQUAL";
            case TokenType::NOT_EQUAL:return "NOT_EQUAL";
            case TokenType::GREATER:return "GREATER";
            case TokenType::GREATER_EQUAL: return "GREATER_EQUAL";
            case TokenType::LESS:return "LESS";
            case TokenType::LESS_EQUAL:return "LESS_EQUAL";
            case TokenType::IDENTIFIER:return "IDENTIFIER";
            case TokenType::INTEGER:return "INTEGER";
            case TokenType::FLOAT:return "FLOAT";
            case TokenType::STRING:return "STRING";
            case TokenType::MOMMY:return "MOMMY";
            case TokenType::EX:return "EX";
            case TokenType::LOYAL:return "LOYAL";
            case TokenType::IF:return "IF";
            case TokenType::ELSE:return "ELSE";
            case TokenType::WHILE:return "WHILE";
            case TokenType::FOR:return "FOR";
            case TokenType::IN:return "IN";
            case TokenType::BREAK:return "BREAK";
            case TokenType::CONTINUE:return "CONTINUE";
            case TokenType::KARMA:return "KARMA";
            case TokenType::TRUE:return "TRUE";
            case TokenType::FALSE:return "FALSE";
            case TokenType::NULL_VALUE:return "NULL_VALUE";
            case TokenType::INVOLVE:return "INVOLVE";
            case TokenType::YAP:return "YAP";
            case TokenType::TYPE_INT:return "TYPE_INT";
            case TokenType::TYPE_FLOAT:return "TYPE_FLOAT";
            case TokenType::TYPE_BOOL:return "TYPE_BOOL";
            case TokenType::TYPE_STRING:return "TYPE_STRING";
            case TokenType::TYPE_DYNAMIC:return "TYPE_DYNAMIC";
            case TokenType::TYPE_VOID:return "TYPE_VOID";
            case TokenType::END_OF_FILE:return "END_OF_FILE";
            case TokenType::UNKNOWN:return "UNKNOWN";
        }

        return "UNKNOWN";
    }

}
