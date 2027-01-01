#include "das/value.hpp"
#include "das/string_object.hpp"

#include <type_traits>

namespace das
{
    const char* value_type(const Value& value)
    {
        return std::visit([](const auto& item) -> const char*
        {
            using T = std::decay_t<decltype(item)>;

            if constexpr (std::is_same_v<T, std::nullptr_t>)
                return "null";
            else if constexpr (std::is_same_v<T, bool>)
                return "bool";
            else if constexpr (std::is_same_v<T, long long>)
                return "int";
            else if constexpr (std::is_same_v<T, double>)
                return "float";
            else if constexpr (std::is_same_v<T, std::string>)
                return "string";
            else if constexpr (std::is_same_v<T, Object*>)
            {
                if (item == nullptr)
                    return "null";
                if (item->type() == ObjectType::STRING)
                    return "string";
                return "object";
            }
            else
                return "unknown";

        }, value.data);
    }

    std::string value_to_string(const Value& value)
    {
        return std::visit([](const auto& item) -> std::string
        {
            using T = std::decay_t<decltype(item)>;

            if constexpr (std::is_same_v<T, std::nullptr_t>)
                return "null";
            else if constexpr (std::is_same_v<T, bool>)
                return item ? "true" : "false";
            else if constexpr (std::is_same_v<T, long long>)
                return std::to_string(item);
            else if constexpr (std::is_same_v<T, double>)
                return std::to_string(item);
            else if constexpr (std::is_same_v<T, std::string>)
                return item;
            else if constexpr (std::is_same_v<T, Object*>)
            {
                if (item == nullptr)
                    return "null";
                if (item->type() == ObjectType::STRING)
                    return static_cast<StringObject*>(item)->value();
                return "<object>";
            }
            else
                return "";
        }, value.data);
    }
}
