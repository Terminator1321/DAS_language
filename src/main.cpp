#include <iostream>
#include <fstream>
#include <string>
#include <iterator>
#include <utility>
#include "das/parser.hpp"
#include "das/ast_printer.hpp"
#include "das/semantic.hpp"
#include "das/bytecode_compiler.hpp"
#include "das/vm.hpp"
#include "das/chunk.hpp"
#include "das/lexer.hpp"

int main(int argc, char *argv[])
{
    // 1. Validate command-line arguments
    if (argc < 2)
    {
        std::cerr << "Usage: das <source_file>\n";
        return 1;
    }

    // 2. Open the source file
    std::ifstream file(argv[1]);

    if (!file.is_open())
    {
        std::cerr << "Error: Could not open file: " << argv[1] << '\n';
        return 1;
    }

    // 3. Read source code
    std::string source{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    file.close();

    // 4. Initialize the lexer
    das::Lexer lexer(source);

    // 5. Generate tokens
    lexer.scan_tokens();

    // 6. Display tokens
    for (const auto &token : lexer.tokens())
    {
        std::cout << token.line << ":" << token.column << "  " << das::token_type_name(token.type) << "  \"" << token.lexeme << "\"\n";
    }

    // 7. Display lexer errors
    for (const auto &error : lexer.errors())
    {
        std::cerr << "Lexer error at " << error.line << ":" << error.column << " - " << error.message << '\n';
    }

    if (!lexer.errors().empty())
    {
        return 1;
    }

    das::Parser parser(lexer.tokens());

    auto statements = parser.parse();

    if (!parser.errors().empty())
    {
        for (const auto &error : parser.errors())
        {
            std::cerr << "[Parser Error] " << error.line << ":" << error.column << " " << error.message << '\n';
        }

        return 1;
    }

    das::AstPrinter printer;

    std::cout << "\n--- DAS AST ---\n";
    std::cout << printer.print(statements);
    das::SemanticAnalyzer analyzer;

    analyzer.analyze(statements);

    if (!analyzer.errors().empty())
    {
        for (const auto &error : analyzer.errors())
        {
            std::cerr << "[Semantic Error] " << error.line << ":" << error.column << " " << error.message << '\n';
        }
        return 1;
    }

    std::cout << "\nSemantic analysis successful!\n";

    // 8. Compile AST into bytecode
    das::Chunk chunk;
    das::BytecodeCompiler compiler;

    if (!compiler.compile(statements, chunk))
    {
        for (const auto &error : compiler.errors())
        {
            std::cerr << "[Compiler Error] "<< error.line << ":" << error.column << " " << error.message << '\n';
        }

        return 1;
    }

    std::cout << "\nBytecode compilation successful!\n";

    // 9. Execute bytecode
    das::VM vm;

    std::cout << "\n--- DAS OUTPUT ---\n";

    if (vm.run(chunk) != das::VMResult::OK)
    {
        std::cerr << "DAS execution failed.\n";
        return 1;
    }

    return 0;

    return lexer.errors().empty() ? 0 : 1;
}