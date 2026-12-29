#pragma once

#include "das/token.hpp"
#include <string>
#include <vector>
#include <unordered_map>

namespace das {
    struct LexError {
        std::string message;
        std::size_t line;
        std::size_t column;
    };

    class Lexer {
        private:
            // Source code being processed
            std::string source_;

            // Generated tokens
            std::vector<Token> tokens_;

            // Lexer errors
            std::vector<LexError> errors_;

            // Current scanning position
            std::size_t start_ = 0;
            std::size_t current_ = 0;

            // Source location tracking
            std::size_t line_ = 1;
            std::size_t column_ = 1;
            std::size_t start_line_ = 1;
            std::size_t start_column_ = 1;

        public:
            explicit Lexer(std::string source);
            void scan_tokens();
            const std::vector<Token>& tokens() const;
            const std::vector<LexError>& errors() const;

        private:
            bool is_at_end() const;
            char advance();
            char peek() const;
            char peek_next() const;
            bool match(char expected);
            void add_token(TokenType type);
            void scan_token();
            void skip_whitespace();
            void scan_identifier();
            void scan_number();
            void scan_string();
            void report_error(const std::string& message);
            bool is_alpha(char character) const;
            bool is_digit(char character) const;
            bool is_alphanumeric(char character) const;
            TokenType check_keyword(const std::string& text);
            void skip_single_line_comment();
            void skip_multiline_comment();
        };
}
