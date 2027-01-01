
#pragma once

#include "das/object.hpp"

#include <memory>
#include <vector>
#include <type_traits>
#include <utility>
#include <cstddef>

namespace das
{
    class Heap
    {
    private:
        std::vector<std::unique_ptr<Object>> objects_;

    public:
        Heap() = default;
        ~Heap() = default;

        // Heap objects must not be copied.
        Heap(const Heap&) = delete;
        Heap& operator=(const Heap&) = delete;

        // Allocate and register an object.
        template <typename T, typename... Args>
        T* allocate(Args&&... args)
        {
            static_assert(std::is_base_of_v<Object, T>,"Heap objects must inherit from Object.");
            auto object = std::make_unique<T>(std::forward<Args>(args)...);
            T* pointer = object.get();
            objects_.push_back(std::move(object));
            return pointer;
        }

        // Number of currently allocated objects.
        std::size_t object_count() const noexcept
        {
            return objects_.size();
        }

        // Release all allocated objects.
        void clear() noexcept
        {
            objects_.clear();
        }
    };
}
