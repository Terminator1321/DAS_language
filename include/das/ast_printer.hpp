#pragma once

#include "das/statement.hpp"

#include <memory>
#include <string>
#include <vector>

namespace das
{

    class AstPrinter
    {
    public:
        std::string print(const std::vector<std::unique_ptr<Stmt>> &statements) const;

    private:
        std::string print_statement(const Stmt &statement) const;
        std::string print_expression(const Expr &expression) const;
    };

}
