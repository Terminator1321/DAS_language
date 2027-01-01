#pragma once
#include "das/object_type.hpp"

namespace das
{
    class Object
    {
    private:
        ObjectType type_;
        bool marked_ = false;

    public:
        explicit Object(ObjectType type) : type_(type){}
        virtual ~Object() = default;

        // Prevent accidental copying of heap objects.
        Object(const Object&) = delete;
        Object& operator=(const Object&) = delete;

        ObjectType type() const noexcept
        {
            return type_;
        }

        bool is_marked() const noexcept
        {
            return marked_;
        }

        void mark() noexcept
        {
            marked_ = true;
        }

        void unmark() noexcept
        {
            marked_ = false;
        }
    };
}
