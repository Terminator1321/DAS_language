
#pragma once

#include "das/object.hpp"

#include <string>
#include <variant>
#include <cstddef>
#include <utility>

namespace das
{
    using ValueData = std::variant<std::nullptr_t,bool,long long,double,std::string,Object*>;

    struct Value
    {
        ValueData data;
        Value() : data(nullptr) {}

        explicit Value(std::nullptr_t) : data(nullptr) {}
        explicit Value(bool value) : data(value) {}
        explicit Value(long long value) : data(value) {}
        explicit Value(double value) : data(value) {}
        explicit Value(std::string value) : data(std::move(value)) {}
        explicit Value(Object* object) : data(object) {}
    };

    const char* value_type(const Value& value);
    std::string value_to_string(const Value& value);
}
