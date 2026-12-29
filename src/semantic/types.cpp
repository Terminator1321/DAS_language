#include "das/types.hpp"

namespace das
{
    const char *value_type_name(ValueType type)
    {
        switch (type)
        {
        case ValueType::INT:
            return "int";
        case ValueType::FLOAT:
            return "float";
        case ValueType::BOOL:
            return "bool";
        case ValueType::STRING:
            return "string";
        case ValueType::NULL_TYPE:
            return "null";
        case ValueType::DYNAMIC:
            return "dynamic";
        case ValueType::VOID:
            return "void";
        case ValueType::ERROR:
            return "error";
        }
        return "unknown";
    }
}