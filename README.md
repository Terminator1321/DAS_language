# DAS

DAS is an experimental programming language implemented in C++20. This repository contains its lexer, parser, semantic analyzer, bytecode compiler, and stack-based virtual machine.

> DAS is under active development. Syntax and supported behavior may change as the implementation evolves.

## Features

- Variables with mutable (`ex`) and immutable (`loyal`) declarations
- Integer, floating-point, boolean, string, dynamic, and void type names
- Arithmetic, comparisons, assignments, and function calls
- Conditional branches and `while` / `for` loops, including `break` and `continue`
- Functions with typed parameters and return types
- Semantic checks followed by bytecode execution on a small VM

## Quick start

### Requirements

- CMake 3.20 or newer
- A C++20 compiler (such as a recent MSVC, GCC, or Clang)

### Configure and build

From the repository root:

```sh
cmake -S . -B build
cmake --build build --config Release
```

The executable target is `das`. Depending on the generator and platform, find it under `build/` or `build/Release/` (Windows).

### Run a program

```sh
das examples/hello.das
```

On Windows, the executable is typically `build\Release\das.exe` with a Visual Studio generator, or `build\das.exe` with a single-configuration generator. The current CLI displays tokens and the AST, then performs semantic analysis, compiles bytecode, and runs it.

## Example

```das
ex first = 5;
loyal second = 10;

mommy add(a: int, b: int): int {
    karma a + b;
}

yap add(first, second);
```

Here `ex` declares a mutable variable, `loyal` declares an immutable one, `mommy` starts a function declaration, `karma` returns a value, and `yap` prints an expression.

## Project structure

```text
include/das/       Shared interfaces, AST nodes, types, bytecode, and runtime values
src/lexer/         Source scanning and tokenization
src/parser/        Parsing and AST printing
src/semantic/      Name, scope, and type analysis
src/compiler/      AST-to-bytecode compilation
src/runtime/       Bytecode chunks, values, and virtual machine
tests/             Lexer, value, and VM test programs
examples/          Small DAS source programs
docs/index.html    Development documentation
```

The source pipeline is: source text → tokens → AST → semantic checks → bytecode → VM execution. Start with the matching header in `include/das/` when exploring a component's interface.

## Development

Build individual test executables with CMake:

```sh
cmake --build build --target das_tests das_value_tests das_vm_tests
```

Run the resulting executable(s) from the build directory. These targets cover the lexer, runtime values, and VM respectively. Compiler warnings are enabled by the project for MSVC and GCC/Clang builds.

For a component-by-component explanation of the headers and development flow, open [`docs/index.html`](docs/index.html).

## License

DAS is licensed under the [MIT License](LICENSE).

Copyright © 2026 Rohan Das (Terminator1321).

You are free to use, modify, distribute, and commercially use this software under the terms of the MIT License.
