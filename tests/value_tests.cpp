
#include "das/value.hpp"

#include <iostream>
#include <cassert>

int main()
{
    using namespace das;

    Value a(100LL);
    Value b(99.5);
    Value c(true);
    Value d(std::string("DAS"));
    Value e(nullptr);

    assert(value_type(a) == std::string("int"));
    assert(value_type(b) == std::string("float"));
    assert(value_type(c) == std::string("bool"));
    assert(value_type(d) == std::string("string"));
    assert(value_type(e) == std::string("null"));
    assert(value_to_string(a) == "100");
    assert(value_to_string(c) == "true");
    assert(value_to_string(d) == "DAS");
    assert(value_to_string(e) == "null");

    std::cout << "All runtime value tests passed!\n";

    return 0;
}
