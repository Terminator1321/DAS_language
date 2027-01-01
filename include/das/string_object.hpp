#pragma once

#include "das/object.hpp"

#include <string>
#include <utility>

namespace das
{
    class StringObject : public Object
    {
    private:
        std::string value_;

    public:
        explicit StringObject(std::string value) : Object(ObjectType::STRING),value_(std::move(value)){}

        const std::string& value() const noexcept
        {
            return value_;
        }
    };
}
