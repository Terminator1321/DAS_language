#include "das/ast_printer.hpp"

#include <sstream>
#include <iomanip>
#include <type_traits>
#include <variant>

namespace das
{
    std::string AstPrinter::print(const std::vector<std::unique_ptr<Stmt>> &statements) const
    {
        std::ostringstream output;
        for (const auto &statement : statements)
        {
            output << print_statement(*statement) << '\n';
        }
        return output.str();
    }

    std::string AstPrinter::print_expression(const Expr &expression) const
    {
        // Handle different expression types using dynamic_cast
        if (auto *literal = dynamic_cast<const LiteralExpr *>(&expression))
        {
            return std::visit([](const auto &value) -> std::string
                              {
                                  using T = std::decay_t<decltype(value)>;

                                  if constexpr (std::is_same_v<T, std::nullptr_t>)
                                  {
                                      return "null";
                                  }
                                  else if constexpr (std::is_same_v<T, bool>)
                                  {
                                      return value ? "true" : "false";
                                  }
                                  else if constexpr (std::is_same_v<T, std::string>)
                                  {
                                      return "\"" + value + "\"";
                                  }
                                  else
                                  {
                                      std::ostringstream out;
                                      out << std::setprecision(15) << value;
                                      return out.str();
                                  } },
                              literal->value);
        }

        if (auto *variable = dynamic_cast<const VariableExpr *>(&expression))
        {
            return variable->name.lexeme;
        }

        if (auto *grouping = dynamic_cast<const GroupingExpr *>(&expression))
        {
            return "(group " + print_expression(*grouping->expression) + ")";
        }

        if (auto *unary = dynamic_cast<const UnaryExpr *>(&expression))
        {
            return "(" + unary->operation.lexeme + " " + print_expression(*unary->right) + ")";
        }

        if (auto *binary = dynamic_cast<const BinaryExpr *>(&expression))
        {
            return "(" + binary->operation.lexeme + " " + print_expression(*binary->left) + " " + print_expression(*binary->right) + ")";
        }

        if (auto *assignment = dynamic_cast<const AssignmentExpr *>(&expression))
        {
            return "(= " + assignment->name.lexeme + " " + print_expression(*assignment->value) + ")";
        }

        if (auto *call = dynamic_cast<const CallExpr *>(&expression))
        {
            std::string result = "(call " + print_expression(*call->callee);
            for (const auto &argument : call->arguments)
            {
                result += " " + print_expression(*argument);
            }
            return result + ")";
        }
        return "<unknown expression>";
    }

    std::string AstPrinter::print_statement(const Stmt &statement) const
    {
        if (auto *variable = dynamic_cast<const VariableStmt *>(&statement))
        {
            std::string result = variable->is_mutable ? "(ex " : "(loyal ";
            result += variable->name.lexeme;
            if (variable->type_annotation.has_value())
            {
                result += " : ";
                result += variable->type_annotation->lexeme;
            }

            result += " ";
            result += print_expression(*variable->initializer);
            result += ")";
            return result;
        }

        if (auto *print = dynamic_cast<const PrintStmt *>(&statement))
        {
            return "(yap " + print_expression(*print->expression) + ")";
        }

        if (auto *expression = dynamic_cast<const ExpressionStmt *>(&statement))
        {
            return print_expression(*expression->expression);
        }

        if (auto *block = dynamic_cast<const BlockStmt *>(&statement))
        {
            std::string result = "(block";
            for (const auto &child : block->statements)
            {
                result += "\n  " + print_statement(*child);
            }
            return result + ")";
        }

        if (auto *conditional = dynamic_cast<const IfStmt *>(&statement))
        {
            std::string result = "(if " + print_expression(*conditional->condition) + " " + print_statement(*conditional->then_branch);

            if (conditional->else_branch)
            {
                result += " " + print_statement(*conditional->else_branch);
            }
            return result + ")";
        }
        if (auto *loop = dynamic_cast<const WhileStmt *>(&statement))
        {
            return "(while " + print_expression(*loop->condition) + " " + print_statement(*loop->body) + ")";
        }
        if (dynamic_cast<const BreakStmt *>(&statement))
        {
            return "(break)";
        }

        if (dynamic_cast<const ContinueStmt *>(&statement))
        {
            return "(continue)";
        }

        if (auto *loop = dynamic_cast<const ForStmt *>(&statement))
        {
            std::string result = "(for ";
            result += loop->initializer ? print_statement(*loop->initializer) : "nil";
            result += " ";
            result += loop->condition ? print_expression(*loop->condition) : "true";
            result += " ";
            result += loop->increment ? print_expression(*loop->increment) : "nil";
            result += " ";
            result += print_statement(*loop->body);
            return result + ")";
        }

        if (auto *function = dynamic_cast<const FunctionStmt *>(&statement))
        {
            std::string result = "(mommy " + function->name.lexeme + " (";

            for (std::size_t i = 0; i < function->parameters.size(); ++i)
            {
                if (i > 0)
                    result += ", ";

                result += function->parameters[i].name.lexeme;
                result += ": ";
                result += function->parameters[i].type.lexeme;
            }

            result += ") : ";
            result += function->return_type.lexeme;
            result += " ";
            result += print_statement(*function->body);

            return result + ")";
        }

        if (auto *return_stmt = dynamic_cast<const ReturnStmt *>(&statement))
        {
            if (return_stmt->value)
            {
                return "(karma " + print_expression(*return_stmt->value) + ")";
            }

            return "(karma)";
        }
        return "<unknown statement>";
    }
}