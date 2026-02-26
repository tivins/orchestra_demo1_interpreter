# Typed interpreter (C++20)

Interpreter pipeline: source → lexer → parser → AST (typed) → type check → codegen → VM. The source language uses explicit types (`int`, `string`, `bool`) for parameters and variables; the interpreter type-checks before generating bytecode.

## Build

Requires **C++20** (e.g. GCC 13+, Clang 15+) and **CMake 3.16+**.

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

## Tests

```bash
cd build && ctest --output-on-failure
```

## Layout

- **lexer** — Tokenization: type keywords (`int`, `string`, `bool`), identifiers, literals, punctuation. API: `lexer::tokenize(source)` → `std::vector<Token>`.
- **types** — Static type representation: `TypeKind` enum (`Int`, `String`, `Bool`); `types::to_string(TypeKind)`. Header-only `include/types/type_kind.hpp`.
- **ast** — Typed AST: `FunctionSignature`, `TypedParam`, `VarDecl`, expression/statement nodes (`Expr`/`Stmt` variants), `Function`, `Program`. Header-only `include/ast/ast.hpp`.
- **typecheck** — Type-checking pass: `typecheck::check(program)` returns a list of `TypeError` (empty on success). Validates assignments, function calls, return types, and operators; reports clear type mismatch and undefined-symbol errors. `include/typecheck/typecheck.hpp`, `src/typecheck/typecheck.cpp`. Tests: `tests/test_typecheck.cpp`.
- **codegen** — Code generator: `codegen::generate(program)` turns a type-checked AST into bytecode (`std::vector<Instruction>`) and a symbol table (globals: name → slot + type; functions: name → PC + `num_locals` + signature). Opcodes compatible with 310/314. `include/codegen/instruction.hpp`, `include/codegen/codegen.hpp`, `src/codegen/codegen.cpp`. Tests: `tests/test_codegen.cpp`.
- **vm** — VM (as in 314): `Value` = `std::variant<int, bool, std::string>`, operand stack, call frames (sized by `num_locals`), `load(CodegenResult)` and `run()`. Compatible with 310/314 opcodes. `include/vm/value.hpp`, `include/vm/vm.hpp`, `src/vm/vm.cpp`. Tests: `tests/test_vm.cpp`.
- **parser** — Recursive-descent parser: `parser::parse(tokens)` → `ParseResult` (program or error). Grammar with types in function signatures and variable declarations; `include/parser/parser.hpp`, `src/parser/parser.cpp`.

## Usage

- **Run program**: `./build/interpreter source.txt` or `./build/interpreter` (read from stdin). Pipeline: parse → type check → codegen → VM run → stdout.
- **Dump bytecode**: `./build/interpreter --dump-bytecode source.txt` — prints human-readable bytecode to stdout.
- **Export bytecode**: `./build/interpreter -o out.bc source.txt` — writes bytecode to `out.bc` and exits (does not run the program).

On parse or type errors the interpreter prints messages to stderr and exits with code 1.

Example: `prog.txt` (see repo) defines `add`, `greet`, and `main`; `./build/interpreter prog.txt` prints `5` and `Hello, World`. Invalid programs (e.g. `int x = "hello";` or `print(add("a", "b"));`) are rejected with type error messages to stderr.
