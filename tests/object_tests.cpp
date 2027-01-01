#include "das/object.hpp"
#include "das/heap.hpp"
#include "das/value.hpp"
#include "das/string_object.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <variant>

using namespace das;

class TestObject : public das::Object
{
public:
    int value;
    explicit TestObject(int value) : Object(das::ObjectType::STRING), value(value) {}
};

int main()
{
    // Stage 1: Object tests
    TestObject object(100);

    assert(object.type() == das::ObjectType::STRING);
    assert(!object.is_marked());

    object.mark();
    assert(object.is_marked());

    object.unmark();
    assert(!object.is_marked());

    std::cout << "[PASS] Object type\n";
    std::cout << "[PASS] Object marking\n";
    std::cout << "[PASS] Object unmarking\n";

    // Stage 2: Heap tests
    das::Heap heap;
    assert(heap.object_count() == 0);
    TestObject *first = heap.allocate<TestObject>(42);

    assert(first != nullptr);
    assert(first->value == 42);
    assert(heap.object_count() == 1);

    std::cout << "[PASS] Heap allocation\n";
    TestObject *second = heap.allocate<TestObject>(99);

    assert(second != nullptr);
    assert(second->value == 99);
    assert(heap.object_count() == 2);

    std::cout << "[PASS] Multiple allocations\n";
    // Verify that existing pointers remain valid.
    assert(first->value == 42);
    std::cout << "[PASS] Stable object pointers\n";
    heap.clear();
    assert(heap.object_count() == 0);
    std::cout << "[PASS] Heap cleanup\n";

    // Stage 3: Value integration

    TestObject *heap_object = heap.allocate<TestObject>(123);

    Value object_value(heap_object);

    assert(std::holds_alternative<Object *>(object_value.data));
    assert(std::get<Object *>(object_value.data) == heap_object);

    assert(std::string(value_type(object_value)) == "object");
    assert(value_to_string(object_value) == "<object>");

    std::cout << "[PASS] Object stored in Value\n";
    std::cout << "[PASS] Object pointer retrieval\n";
    std::cout << "[PASS] Object type identification\n";
    std::cout << "[PASS] Object string conversion\n";

    Value primitive_value(42LL);

    assert(std::get<long long>(primitive_value.data) == 42);
    assert(std::string(value_type(primitive_value)) == "int");

    std::cout << "[PASS] Primitive Value compatibility\n";

    // Stage 4: StringObject

    Heap string_heap;

    StringObject *str = string_heap.allocate<StringObject>("Hello DAS!");

    assert(str->type() == ObjectType::STRING);
    assert(str->value() == "Hello DAS!");
    assert(string_heap.object_count() == 1);

    std::cout << "[PASS] StringObject allocation\n";
    std::cout << "[PASS] StringObject type\n";
    std::cout << "[PASS] StringObject value retrieval\n";

    // StringObject + Value integration

    Value string_value(static_cast<Object *>(str));

    assert(std::string(value_type(string_value)) == "string");
    assert(value_to_string(string_value) == "Hello DAS!");

    std::cout << "[PASS] StringObject stored in Value\n";
    std::cout << "[PASS] StringObject type identification\n";
    std::cout << "[PASS] StringObject content conversion\n";
    return 0;
}
