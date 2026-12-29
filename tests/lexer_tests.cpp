#include "das/lexer.hpp"
#include <iostream>
#include <string>
#include <iterator>
int tests_passed = 0;
int tests_failed = 0;

void expect(bool condition, const std::string &test_name)
{
    if (condition)
    {
        std::cout << "[PASS] " << test_name << '\n';
        tests_passed++;
    }
    else
    {
        std::cout << "[FAIL] " << test_name << '\n';
        tests_failed++;
    }
}

int main()
{
    std::cout << "DAS Lexer Tests\n\n";
    // Test
    das::Lexer comment_lexer(
        "ex age = 20;\n"
        "/\\ single-line comment /\\\n"
        "yap age;\n"
        "\\/\n"
        "multiline comment: + - * / \"ignored\"\n"
        "\\/\n"
        "ex price = 99;\n");

    comment_lexer.scan_tokens();
    const auto &comment_tokens = comment_lexer.tokens();
    expect(comment_lexer.errors().empty(), "No errors in valid comments");
    expect(comment_tokens.size() == 14, "Correct token count after removing comments");
    expect(comment_tokens[0].type == das::TokenType::EX, "Token before comments");
    expect(comment_tokens[5].type == das::TokenType::YAP, "Token after single-line comment");
    expect(comment_tokens[8].type == das::TokenType::EX, "Token after multiline comment");
    expect(comment_tokens[13].type == das::TokenType::END_OF_FILE, "EOF after comments");
    std::cout << "\n--------------------\n";
    std::cout << "Passed: " << tests_passed << '\n';
    std::cout << "Failed: " << tests_failed << '\n';

    return tests_failed == 0 ? 0 : 1;
}