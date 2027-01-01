
cmake_minimum_required(VERSION 3.20)

project(DAS
    VERSION 0.1.0
    DESCRIPTION "DAS Programming Language"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(das
    src/main.cpp
    src/lexer/token.cpp
    src/lexer/lexer.cpp
    src/parser/parser.cpp
    src/parser/ast_printer.cpp
    src/semantic/semantic.cpp
    src/semantic/types.cpp
    src/runtime/value.cpp
    src/runtime/chunk.cpp
    src/runtime/vm.cpp
    src/compiler/bytecode_compiler.cpp
)

target_include_directories(das PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(das PRIVATE /W4)
else()
    target_compile_options(das PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(das_tests
    tests/lexer_tests.cpp
    src/lexer/token.cpp
    src/lexer/lexer.cpp
)

target_include_directories(das_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

add_executable(das_value_tests
    tests/value_tests.cpp
    src/runtime/value.cpp
)

target_include_directories(das_value_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

add_executable(das_vm_tests
    tests/vm_tests.cpp
    src/runtime/value.cpp
    src/runtime/chunk.cpp
    src/runtime/vm.cpp
)

target_include_directories(das_vm_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

add_executable(das_object_tests
    tests/object_tests.cpp
    src/runtime/value.cpp
)

target_include_directories(das_object_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)